#!/usr/bin/env bash
# ==============================================================================
# Codexion Evaluation Suite (42 School Scale Validator)
# Covers:
#   1. Preliminaries: Makefile, binary name, flags (-Wall -Wextra -Werror -pthread),
#      README.md structure, and global mutable variable check
#   2. Easy: 1-coder burnout, feasible FIFO (10 compiles), feasible EDF (7 compiles)
#   3. Less Easy: Infeasible burnout timing (<= 10ms tolerance, last line),
#      strict log serialization, 2-dongle-before-compile rule, no dongle duplication
#   4. Medium: Dongle cooldown enforcement (400ms), FIFO vs EDF scheduling behavior
#      under heavy contention (800ms cooldown), phase duration accuracy
#   5. Concurrency & Memory: Valgrind (leaks), Helgrind, DRD, ThreadSanitizer
#   6. Recode (--lifo): Compare FIFO vs LIFO dongle grant order during defense
# ==============================================================================

set -u

# --- Colors & Formatting ------------------------------------------------------
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
BOLD='\033[1m'
NC='\033[0m'

PASS_COUNT=0
FAIL_COUNT=0
WARN_COUNT=0

RUNS_PER_TEST=1
RUN_RACES=1
LIFO_MODE=0
ONLY_RACES=0
BIN="./codexion"
TMP_DIR="$(mktemp -d /tmp/codexion_eval.XXXXXX)"

cleanup() {
    rm -rf "$TMP_DIR"
}
trap cleanup EXIT

usage() {
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  --quick         Skip Valgrind / Helgrind / DRD / TSan checks"
    echo "  --only-races    Run only memory leak, data race, and deadlock checks"
    echo "  --runs N        Run each benchmark N times (default: 1, recommended: 3)"
    echo "  --lifo          Run the FIFO-to-LIFO recode verification workflow"
    echo "  --bin PATH      Path to codexion binary (default: ./codexion)"
    echo "  -h, --help      Show this help message"
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --quick)
            RUN_RACES=0
            shift
            ;;
        --only-races)
            ONLY_RACES=1
            shift
            ;;
        --runs)
            RUNS_PER_TEST="${2:-1}"
            shift 2
            ;;
        --lifo)
            LIFO_MODE=1
            shift
            ;;
        --bin)
            BIN="${2:-./codexion}"
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Unknown option: $1"
            usage
            exit 1
            ;;
    esac
done

pass() {
    echo -e "  ${GREEN}[PASS]${NC} $1"
    PASS_COUNT=$((PASS_COUNT + 1))
}

fail() {
    echo -e "  ${RED}[FAIL]${NC} $1"
    FAIL_COUNT=$((FAIL_COUNT + 1))
}

warn() {
    echo -e "  ${YELLOW}[WARN]${NC} $1"
    WARN_COUNT=$((WARN_COUNT + 1))
}

section() {
    echo ""
    echo -e "${BOLD}${BLUE}======================================================================${NC}"
    echo -e "${BOLD}${BLUE} $1${NC}"
    echo -e "${BOLD}${BLUE}======================================================================${NC}"
}

# --- Embedded Python Log Validator --------------------------------------------
cat << 'EOF' > "$TMP_DIR/validate_logs.py"
import re
import sys
import json

LINE_RE = re.compile(
    r"^(\d+)\s+(\d+)\s+(has taken a dongle|is compiling|is debugging|is refactoring|burned out)$"
)

def parse_and_validate(
    log_path,
    num_coders,
    time_to_burnout,
    time_to_compile,
    time_to_debug,
    time_to_refactor,
    required_compiles,
    cooldown,
    expect_burnout,
    expected_burnout_time=None,
    burnout_tolerance=15,
    phase_tolerance=45,
    cooldown_tolerance=15,
):
    errors = []
    warnings = []

    with open(log_path, "r", encoding="utf-8", errors="replace") as f:
        raw_lines = [line.rstrip("\r\n") for line in f if line.strip() != ""]

    if not raw_lines:
        return False, ["Output is completely empty."], [], {}

    events = []
    for idx, line in enumerate(raw_lines, start=1):
        m = LINE_RE.match(line)
        if not m:
            errors.append(
                f"Line {idx}: Malformed or interleaved log line -> {line!r}"
            )
            continue
        ts = int(m.group(1))
        cid = int(m.group(2))
        action = m.group(3)
        if cid < 1 or cid > num_coders:
            errors.append(
                f"Line {idx}: Invalid coder ID {cid} (expected 1..{num_coders})."
            )
        events.append((idx, ts, cid, action))

    if not events:
        return False, errors, warnings, {}

    # Check timestamp monotonicity (allow tiny 2ms OS thread scheduling jitter)
    for i in range(1, len(events)):
        prev_idx, prev_ts, _, _ = events[i - 1]
        curr_idx, curr_ts, _, _ = events[i]
        if curr_ts + 2 < prev_ts:
            warnings.append(
                f"Timestamps out of order between line {prev_idx} ({prev_ts}ms) and line {curr_idx} ({curr_ts}ms)."
            )

    # Check burnout rules
    burnout_events = [e for e in events if e[3] == "burned out"]
    if expect_burnout:
        if len(burnout_events) == 0:
            errors.append("Expected a coder to burn out, but no 'burned out' log was printed.")
        else:
            if len(burnout_events) > 1:
                errors.append(f"Multiple 'burned out' lines printed ({len(burnout_events)}).")
            b_idx, b_ts, b_cid, _ = burnout_events[0]
            if b_idx != events[-1][0]:
                errors.append(
                    f"'burned out' was printed at line {b_idx}, but total lines = {events[-1][0]}. It MUST be the LAST line printed."
                )
            if expected_burnout_time is not None:
                diff = abs(b_ts - expected_burnout_time)
                if diff > burnout_tolerance:
                    errors.append(
                        f"Burnout timestamp {b_ts}ms differs from expected ~{expected_burnout_time}ms by {diff}ms (tolerance: {burnout_tolerance}ms)."
                    )
    else:
        if len(burnout_events) > 0:
            b_idx, b_ts, b_cid, _ = burnout_events[0]
            errors.append(
                f"Unexpected burnout: coder {b_cid} burned out at {b_ts}ms (line {b_idx})."
            )

    # Per-coder state machine, dongle ownership, cooldown, and phase timing checks
    coder_events = {c: [] for c in range(1, num_coders + 1)}
    for e in events:
        if 1 <= e[2] <= num_coders:
            coder_events[e[2]].append(e)

    held_dongles = {c: 0 for c in range(1, num_coders + 1)}
    currently_compiling = {c: False for c in range(1, num_coders + 1)}
    compile_counts = {c: 0 for c in range(1, num_coders + 1)}
    dongle_grant_order = []
    last_release_ts = {c: None for c in range(1, num_coders + 1)}
    release_timestamps = []

    for idx, ts, cid, action in events:
        if cid < 1 or cid > num_coders:
            continue

        if action == "has taken a dongle":
            held_dongles[cid] += 1
            if held_dongles[cid] > 2:
                errors.append(
                    f"Line {idx}: Coder {cid} holds {held_dongles[cid]} dongles (> 2)."
                )
            total_held = sum(held_dongles.values())
            if total_held > num_coders:
                errors.append(
                    f"Line {idx}: Total dongles held across all coders is {total_held} > {num_coders} (dongle duplication!)."
                )
            # Same-coder cooldown check
            if cooldown > 0 and last_release_ts[cid] is not None and held_dongles[cid] == 1:
                elapsed = ts - last_release_ts[cid]
                if elapsed + cooldown_tolerance < cooldown:
                    errors.append(
                        f"Line {idx}: Coder {cid} re-acquired a dongle only {elapsed}ms after releasing (cooldown={cooldown}ms)."
                    )

        elif action == "is compiling":
            if held_dongles[cid] != 2:
                errors.append(
                    f"Line {idx}: Coder {cid} started compiling while holding {held_dongles[cid]} dongle(s) instead of 2."
                )
            c_hist = [x for x in coder_events[cid] if x[0] < idx]
            if len(c_hist) < 2 or c_hist[-1][3] != "has taken a dongle" or c_hist[-2][3] != "has taken a dongle":
                errors.append(
                    f"Line {idx}: Coder {cid} 'is compiling' not preceded by two 'has taken a dongle' actions for that coder."
                )

            # Global dongle conservation + cooldown check
            if cooldown > 0:
                active_cooldown_releases = sum(
                    1 for r_ts in release_timestamps
                    if 0 <= (ts - r_ts) < (cooldown - cooldown_tolerance)
                )
                active_compilers = sum(1 for v in currently_compiling.values() if v)
                unavailable_dongles = 2 * (active_compilers + active_cooldown_releases)
                if unavailable_dongles + 2 > num_coders:
                    errors.append(
                        f"Line {idx}: Coder {cid} began compiling at {ts}ms while {unavailable_dongles}/{num_coders} dongles were still held or in {cooldown}ms cooldown."
                    )

            currently_compiling[cid] = True
            compile_counts[cid] += 1
            dongle_grant_order.append((ts, cid))

            # No dongle duplication: adjacent coders in ring (for N >= 2) share a dongle
            if num_coders >= 2:
                left_c = num_coders if cid == 1 else cid - 1
                right_c = 1 if cid == num_coders else cid + 1
                if currently_compiling[left_c]:
                    errors.append(
                        f"Line {idx}: Dongle duplication! Adjacent coders {left_c} and {cid} are compiling simultaneously at {ts}ms."
                    )
                if currently_compiling[right_c]:
                    errors.append(
                        f"Line {idx}: Dongle duplication! Adjacent coders {right_c} and {cid} are compiling simultaneously at {ts}ms."
                    )

        elif action == "is debugging":
            if not currently_compiling[cid]:
                errors.append(
                    f"Line {idx}: Coder {cid} started debugging without compiling first."
                )
            currently_compiling[cid] = False
            held_dongles[cid] = 0
            last_release_ts[cid] = ts
            release_timestamps.append(ts)

        elif action == "is refactoring":
            c_hist = [x for x in coder_events[cid] if x[0] < idx]
            if not c_hist or c_hist[-1][3] != "is debugging":
                errors.append(
                    f"Line {idx}: Coder {cid} started refactoring without debugging first."
                )

    # Check phase durations on completed phases
    for cid, c_evs in coder_events.items():
        for i in range(len(c_evs) - 1):
            _, t1, _, a1 = c_evs[i]
            _, t2, _, a2 = c_evs[i + 1]
            if a2 == "burned out":
                continue
            dt = t2 - t1
            if a1 == "is compiling" and a2 == "is debugging":
                if dt + 5 < time_to_compile or dt > time_to_compile + phase_tolerance:
                    warnings.append(
                        f"Coder {cid} compile duration was {dt}ms (expected ~{time_to_compile}ms)."
                    )
            elif a1 == "is debugging" and a2 == "is refactoring":
                if dt + 5 < time_to_debug or dt > time_to_debug + phase_tolerance:
                    warnings.append(
                        f"Coder {cid} debug duration was {dt}ms (expected ~{time_to_debug}ms)."
                    )
            elif a1 == "is refactoring" and a2 == "has taken a dongle":
                if dt + 5 < time_to_refactor:
                    warnings.append(
                        f"Coder {cid} refactor duration was {dt}ms (expected >= {time_to_refactor}ms)."
                    )

    # Verify required compiles when no burnout is expected
    if not expect_burnout:
        for cid, count in compile_counts.items():
            if count < required_compiles:
                errors.append(
                    f"Coder {cid} only compiled {count} times (required >= {required_compiles})."
                )

    summary = {
        "total_lines": len(events),
        "compile_counts": compile_counts,
        "grant_sequence": [cid for _, cid in dongle_grant_order],
        "burnout": burnout_events[0] if burnout_events else None,
    }
    return len(errors) == 0, errors, warnings, summary


if __name__ == "__main__":
    args = sys.argv[1:]
    log_path = args[0]
    n_coders = int(args[1])
    t_burn = int(args[2])
    t_comp = int(args[3])
    t_deb = int(args[4])
    t_ref = int(args[5])
    n_req = int(args[6])
    cd = int(args[7])
    exp_burn = args[8] == "1"
    exp_burn_ts = int(args[9]) if args[9] != "none" else None
    burn_tol = int(args[10]) if len(args) > 10 else 15
    json_out = args[11] if len(args) > 11 else None

    ok, errs, warns, summary = parse_and_validate(
        log_path,
        n_coders,
        t_burn,
        t_comp,
        t_deb,
        t_ref,
        n_req,
        cd,
        exp_burn,
        exp_burn_ts,
        burn_tol,
    )

    if json_out:
        with open(json_out, "w", encoding="utf-8") as jf:
            json.dump(summary, jf)

    for w in warns[:5]:
        print(f"WARN: {w}")
    if len(warns) > 5:
        print(f"WARN: ... and {len(warns) - 5} more timing warnings.")

    if not ok:
        for e in errs[:10]:
            print(f"ERR:  {e}")
        if len(errs) > 10:
            print(f"ERR:  ... and {len(errs) - 10} more errors.")
        sys.exit(1)
    sys.exit(0)
EOF

run_benchmark() {
    local label="$1"
    local n_coders="$2"
    local t_burn="$3"
    local t_comp="$4"
    local t_deb="$5"
    local t_ref="$6"
    local n_req="$7"
    local cd="$8"
    local sched="$9"
    local exp_burn="${10}"
    local exp_burn_ts="${11}"
    local burn_tol="${12}"
    local timeout_sec="${13}"
    local json_out="${14:-}"

    local log_file="$TMP_DIR/run_${RANDOM}_${RANDOM}.log"
    local val_out="$TMP_DIR/val_${RANDOM}_${RANDOM}.txt"

    echo -e "  ${CYAN}Running:${NC} $BIN $n_coders $t_burn $t_comp $t_deb $t_ref $n_req $cd $sched"

    timeout "${timeout_sec}s" "$BIN" "$n_coders" "$t_burn" "$t_comp" "$t_deb" "$t_ref" "$n_req" "$cd" "$sched" > "$log_file" 2>&1
    local exit_code=$?

    if [[ $exit_code -eq 124 ]]; then
        fail "$label — Program timed out after ${timeout_sec}s (possible deadlock or infinite loop)."
        return 1
    elif [[ $exit_code -gt 128 ]]; then
        local sig=$((exit_code - 128))
        fail "$label — Program crashed with signal $sig (e.g. SIGSEGV/SIGABRT)!"
        return 1
    elif [[ $exit_code -ne 0 ]]; then
        fail "$label — Program exited with non-zero status ($exit_code)."
        head -n 10 "$log_file" | sed 's/^/         /'
        return 1
    fi

    if python3 "$TMP_DIR/validate_logs.py" \
        "$log_file" "$n_coders" "$t_burn" "$t_comp" "$t_deb" "$t_ref" \
        "$n_req" "$cd" "$exp_burn" "$exp_burn_ts" "$burn_tol" "$json_out" > "$val_out" 2>&1; then
        pass "$label"
        if [[ -s "$val_out" ]]; then
            sed 's/^/         /' "$val_out"
        fi
        return 0
    else
        fail "$label"
        sed 's/^/         /' "$val_out"
        echo -e "         ${YELLOW}Last 8 lines of output:${NC}"
        tail -n 8 "$log_file" | sed 's/^/           /'
        return 1
    fi
}

# ==============================================================================
# LIFO RECODE WORKFLOW (--lifo)
# ==============================================================================
if [[ $LIFO_MODE -eq 1 ]]; then
    section "CODEXION RECODE: FIFO -> LIFO VERIFICATION"
    echo "Step 1: Capturing baseline dongle grant order under 'fifo'..."
    FIFO_JSON="$TMP_DIR/fifo_summary.json"
    LIFO_JSON="$TMP_DIR/lifo_summary.json"

    if ! run_benchmark "Baseline FIFO (5 3000 200 200 200 10 800 fifo)" \
        5 3000 200 200 200 10 800 fifo 1 3000 20 25 "$FIFO_JSON"; then
        echo -e "${RED}Baseline FIFO run failed. Fix issues before testing LIFO recode.${NC}"
        exit 1
    fi

    echo ""
    echo -e "${YELLOW}Action Required:${NC} Now ask the evaluated student to change the 'fifo' scheduler"
    echo "into a 'lifo' scheduler (most recent requester served first) in the scheduler/queue logic."
    read -r -p "Press [ENTER] once the code has been modified to recompile and test... "

    if ! make re > "$TMP_DIR/make_lifo.log" 2>&1; then
        fail "Recompilation failed after LIFO edit."
        cat "$TMP_DIR/make_lifo.log"
        exit 1
    fi
    pass "Recompiled successfully after LIFO edit"

    if ! run_benchmark "Recoded LIFO (5 3000 200 200 200 10 800 fifo)" \
        5 3000 200 200 200 10 800 fifo 1 3000 20 25 "$LIFO_JSON"; then
        exit 1
    fi

    python3 - "$FIFO_JSON" "$LIFO_JSON" << 'EOF'
import json, sys
with open(sys.argv[1]) as f1, open(sys.argv[2]) as f2:
    fifo_seq = json.load(f1)["grant_sequence"]
    lifo_seq = json.load(f2)["grant_sequence"]
print(f"  FIFO grant sequence (first 20): {fifo_seq[:20]}")
print(f"  LIFO grant sequence (first 20): {lifo_seq[:20]}")
if fifo_seq != lifo_seq:
    print("  [PASS] Grant order changed between FIFO and LIFO while preserving invariants!")
    sys.exit(0)
else:
    print("  [FAIL] Grant sequence was identical between FIFO and LIFO.")
    sys.exit(1)
EOF
    if [[ $? -eq 0 ]]; then
        pass "FIFO vs LIFO grant order difference confirmed"
    else
        fail "FIFO vs LIFO grant order did not differ"
    fi
    exit 0
fi

# ==============================================================================
# 1. PRELIMINARIES & STATIC CHECKS
# ==============================================================================
if [[ $ONLY_RACES -eq 0 ]]; then
    section "1. PRELIMINARIES (Compilation, Flags, README.md, Globals)"

    # 1.1 Makefile & compilation check
    if [[ -f "Makefile" || -f "makefile" ]]; then
        pass "Makefile found at repository root"
        if grep -E -q -- '-Wall' Makefile makefile 2>/dev/null && \
           grep -E -q -- '-Wextra' Makefile makefile 2>/dev/null && \
           grep -E -q -- '-Werror' Makefile makefile 2>/dev/null && \
           grep -E -q -- '-pthread' Makefile makefile 2>/dev/null; then
            pass "Required compiler flags (-Wall -Wextra -Werror -pthread) found in Makefile"
        else
            warn "Could not verify all of (-Wall -Wextra -Werror -pthread) directly in Makefile text"
        fi

        if make > "$TMP_DIR/make.log" 2>&1; then
            if grep -qi "warning:" "$TMP_DIR/make.log"; then
                fail "Compilation produced warnings (must compile cleanly with -Wall -Wextra -Werror)"
                cat "$TMP_DIR/make.log"
            else
                pass "make succeeded cleanly without warnings"
            fi
        else
            fail "make failed to build the project"
            cat "$TMP_DIR/make.log"
            exit 1
        fi
    else
        fail "No Makefile found at repository root"
    fi

    if [[ -x "$BIN" ]]; then
        pass "Executable binary '$BIN' exists"
    else
        fail "Binary '$BIN' not found or not executable"
        exit 1
    fi

    # 1.2 Global mutable variable check via nm
    if command -v nm >/dev/null 2>&1; then
        GLOBALS=$(nm -C "$BIN" 2>/dev/null | awk '$2 ~ /^[BDG]$/ && $3 !~ /^_/ && $3 !~ /^(stdout|stderr|stdin|__)/ {print $3}')
        if [[ -z "$GLOBALS" ]]; then
            pass "No suspicious global mutable symbols detected in binary (nm check)"
        else
            warn "Global mutable symbols detected in binary (verify manually they do NOT manage dongles, scheduler, or logging):"
            echo "$GLOBALS" | sed 's/^/         - /'
        fi
    fi

    # 1.3 README.md validation
    if [[ -f "README.md" ]]; then
        pass "README.md exists at repository root"
        while IFS= read -r res; do
            case "$res" in
                PASS_FIRST_LINE)
                    pass "README.md first line matches required italicized 42 header format"
                    ;;
                FAIL_FIRST_LINE:*)
                    fail "README.md first line invalid (${res#FAIL_FIRST_LINE: })"
                    ;;
                PASS_SEC:*)
                    pass "README.md contains '${res#PASS_SEC:}' section"
                    ;;
                FAIL_SEC:*)
                    fail "README.md missing required section: '${res#FAIL_SEC:}'"
                    ;;
            esac
        done < <(python3 - << 'EOF'
import re
with open("README.md", "r", encoding="utf-8", errors="replace") as f:
    lines = [l.rstrip("\r\n") for l in f.readlines()]
non_empty = [l.strip() for l in lines if l.strip()]
first_line = non_empty[0] if non_empty else ""
pattern = r"^[\*_]This project has been created as part of the 42 curriculum by [a-zA-Z0-9_-]+(?:,\s*[a-zA-Z0-9_-]+)*[\*_]$"
print("PASS_FIRST_LINE" if re.match(pattern, first_line) else f"FAIL_FIRST_LINE: Got {first_line!r}")
content = "\n".join(lines).lower()
for sec in ["description", "instructions", "resources", "blocking cases handled", "thread synchronization mechanisms"]:
    print(f"PASS_SEC:{sec}" if re.search(rf"^#+\s*{re.escape(sec)}\b", content, re.MULTILINE) else f"FAIL_SEC:{sec}")
EOF
)
    else
        fail "README.md not found at repository root"
    fi

    # 1.4 Invalid arguments handling check
    echo -e "  ${CYAN}Checking invalid argument handling (must not segfault)...${NC}"
    for bad_args in \
        "" \
        "5 800 200 200 200 5 0" \
        "5 800 200 200 200 5 0 invalid_sched" \
        "-5 800 200 200 200 5 0 fifo" \
        "0 800 200 200 200 5 0 fifo"; do
        # shellcheck disable=SC2086
        timeout 3s "$BIN" $bad_args >/dev/null 2>&1
        rc=$?
        if [[ $rc -gt 128 ]]; then
            fail "Crash (signal $((rc - 128))) on invalid arguments: '$bad_args'"
        elif [[ $rc -eq 0 && -z "$bad_args" ]]; then
            fail "Exited 0 with no arguments"
        else
            pass "Handled invalid arguments cleanly without crashing: '$bad_args'"
        fi
    done

    # ==========================================================================
    # 2. CODEXION TESTING - EASY
    # ==========================================================================
    section "2. CODEXION TESTING - EASY (Runs per test: $RUNS_PER_TEST)"

    for ((r=1; r<=RUNS_PER_TEST; r++)); do
        run_benchmark \
            "[Run $r/$RUNS_PER_TEST] 1 coder burnout at ~800ms (1 800 200 200 200 10 0 fifo)" \
            1 800 200 200 200 10 0 fifo 1 800 15 5

        run_benchmark \
            "[Run $r/$RUNS_PER_TEST] 5 coders feasible FIFO, 10 compiles each (5 2000 200 200 200 10 0 fifo)" \
            5 2000 200 200 200 10 0 fifo 0 none 15 15

        run_benchmark \
            "[Run $r/$RUNS_PER_TEST] 5 coders feasible EDF, 7 compiles each (5 2000 200 200 200 7 0 edf)" \
            5 2000 200 200 200 7 0 edf 0 none 15 15
    done

    # ==========================================================================
    # 3. CODEXION TESTING - LESS EASY
    # ==========================================================================
    section "3. CODEXION TESTING - LESS EASY (Burnout Edge Case & Log Invariants)"

    for ((r=1; r<=RUNS_PER_TEST; r++)); do
        run_benchmark \
            "[Run $r/$RUNS_PER_TEST] Infeasible cycle burnout <=10ms tolerance & last line (5 500 200 200 200 100 fifo)" \
            5 500 200 200 200 100 0 fifo 1 500 10 5
    done

    # ==========================================================================
    # 4. CODEXION TESTING - MEDIUM
    # ==========================================================================
    section "4. CODEXION TESTING - MEDIUM (Cooldown & FIFO vs EDF Contention)"

    for ((r=1; r<=RUNS_PER_TEST; r++)); do
        run_benchmark \
            "[Run $r/$RUNS_PER_TEST] Cooldown 400ms enforcement (5 3000 200 200 200 10 400 fifo)" \
            5 3000 200 200 200 10 400 fifo 0 none 15 20

        FIFO_CONT_JSON="$TMP_DIR/fifo_cont_${r}.json"
        EDF_CONT_JSON="$TMP_DIR/edf_cont_${r}.json"

        run_benchmark \
            "[Run $r/$RUNS_PER_TEST] Heavy contention FIFO, cooldown 800ms (5 3000 200 200 200 10 800 fifo)" \
            5 3000 200 200 200 10 800 fifo 1 3000 20 25 "$FIFO_CONT_JSON"
        rc_fifo=$?

        run_benchmark \
            "[Run $r/$RUNS_PER_TEST] Heavy contention EDF, cooldown 800ms (5 3000 200 200 200 10 800 edf)" \
            5 3000 200 200 200 10 800 edf 1 3000 20 25 "$EDF_CONT_JSON"
        rc_edf=$?

        if [[ $rc_fifo -eq 0 && $rc_edf -eq 0 ]]; then
            cmp_res=$(python3 - "$FIFO_CONT_JSON" "$EDF_CONT_JSON" << 'EOF'
import json, sys
with open(sys.argv[1]) as f1, open(sys.argv[2]) as f2:
    print("DIFF" if json.load(f1)["grant_sequence"] != json.load(f2)["grant_sequence"] else "SAME")
EOF
)
            if [[ "$cmp_res" == "DIFF" ]]; then
                pass "[Run $r/$RUNS_PER_TEST] EDF scheduling order differs from FIFO under 800ms cooldown contention"
            else
                warn "[Run $r/$RUNS_PER_TEST] EDF and FIFO grant sequences happened to match on this run (try --runs 3)"
            fi
        fi
    done
fi

# ==============================================================================
# 5. MEMORY LEAKS, DATA RACES & DEADLOCKS
# ==============================================================================
if [[ $RUN_RACES -eq 1 ]]; then
    section "5. MEMORY LEAKS, DATA RACES & DEADLOCKS (Valgrind / Helgrind / DRD / TSan)"

    if command -v valgrind >/dev/null 2>&1; then
        echo -e "  ${CYAN}Running Valgrind memcheck (feasible + burnout cases)...${NC}"
        if timeout 45s valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all --error-exitcode=42 \
            "$BIN" 4 1200 100 100 100 3 0 fifo >"$TMP_DIR/vg_feas.log" 2>&1; then
            pass "Valgrind memcheck (feasible run): 0 memory leaks, 0 errors"
        else
            fail "Valgrind memcheck (feasible run) reported leaks or errors!"
            grep -E "LEAK SUMMARY|definitely lost|indirectly lost|ERROR SUMMARY" "$TMP_DIR/vg_feas.log" | sed 's/^/         /'
        fi

        if timeout 45s valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all --error-exitcode=42 \
            "$BIN" 4 300 150 150 150 5 0 edf >"$TMP_DIR/vg_burn.log" 2>&1; then
            pass "Valgrind memcheck (burnout cleanup run): 0 memory leaks, 0 errors"
        else
            fail "Valgrind memcheck (burnout cleanup run) reported leaks or errors!"
            grep -E "LEAK SUMMARY|definitely lost|indirectly lost|ERROR SUMMARY" "$TMP_DIR/vg_burn.log" | sed 's/^/         /'
        fi

        echo -e "  ${CYAN}Running Valgrind Helgrind (data races & lock-ordering deadlocks)...${NC}"
        if timeout 60s valgrind --tool=helgrind --error-exitcode=42 \
            "$BIN" 4 1500 100 100 100 3 100 edf >"$TMP_DIR/hg.log" 2>&1; then
            pass "Helgrind: 0 data races and 0 lock-ordering issues detected"
        else
            fail "Helgrind detected data races or lock-ordering issues!"
            grep -E "Possible data race|lock order|ERROR SUMMARY" "$TMP_DIR/hg.log" | head -n 15 | sed 's/^/         /'
        fi

        echo -e "  ${CYAN}Running Valgrind DRD (thread error detector)...${NC}"
        if timeout 60s valgrind --tool=drd --error-exitcode=42 \
            "$BIN" 4 1500 100 100 100 3 100 fifo >"$TMP_DIR/drd.log" 2>&1; then
            pass "DRD: 0 threading errors detected"
        else
            fail "DRD detected threading errors!"
            grep -E "Conflicting|ERROR SUMMARY" "$TMP_DIR/drd.log" | head -n 15 | sed 's/^/         /'
        fi
    else
        warn "valgrind not installed — skipping memcheck, helgrind, and drd."
    fi

    # Optional ThreadSanitizer build check in temporary copy
    if command -v cc >/dev/null 2>&1 && [[ -f "Makefile" || -f "makefile" ]]; then
        echo -e "  ${CYAN}Testing ThreadSanitizer (-fsanitize=thread) in isolated build copy...${NC}"
        TSAN_DIR="$TMP_DIR/tsan_repo"
        mkdir -p "$TSAN_DIR"
        cp -R . "$TSAN_DIR/" 2>/dev/null || true
        if (cd "$TSAN_DIR" && make fclean >/dev/null 2>&1 && make CFLAGS="-Wall -Wextra -Werror -pthread -fsanitize=thread -g" LDFLAGS="-pthread -fsanitize=thread" >/dev/null 2>&1); then
            TSAN_CMD=("$TSAN_DIR/codexion" 5 2000 150 150 150 5 200 edf)
            if command -v setarch >/dev/null 2>&1 && setarch "$(uname -m)" -R true >/dev/null 2>&1; then
                TSAN_CMD=(setarch "$(uname -m)" -R "${TSAN_CMD[@]}")
            fi
            if TSAN_OPTIONS="halt_on_error=1" timeout 30s "${TSAN_CMD[@]}" >"$TMP_DIR/tsan.log" 2>&1; then
                pass "ThreadSanitizer (-fsanitize=thread): 0 data races detected"
            elif grep -q "unexpected memory mapping" "$TMP_DIR/tsan.log"; then
                warn "ThreadSanitizer blocked by host kernel ASLR mapping (Helgrind & DRD already verified 0 races)"
            else
                fail "ThreadSanitizer (-fsanitize=thread) reported a data race or failure!"
                head -n 20 "$TMP_DIR/tsan.log" | sed 's/^/         /'
            fi
        else
            warn "Could not auto-inject -fsanitize=thread into Makefile (test manually with CFLAGS='-fsanitize=thread -g')."
        fi
    fi
fi

# ==============================================================================
# FINAL SUMMARY
# ==============================================================================
section "EVALUATION SUMMARY"
echo -e "  ${GREEN}Passed:${NC}   $PASS_COUNT"
echo -e "  ${RED}Failed:${NC}   $FAIL_COUNT"
echo -e "  ${YELLOW}Warnings:${NC} $WARN_COUNT"
echo ""

if [[ $FAIL_COUNT -eq 0 ]]; then
    echo -e "${GREEN}${BOLD}All automated evaluation checks passed!${NC}"
    exit 0
else
    echo -e "${RED}${BOLD}Some evaluation checks failed. Review the details above.${NC}"
    exit 1
fi
