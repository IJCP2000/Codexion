*This project has been created as part of the 42 curriculum by ide-carv*

# CODEXION

## Description

The Codexion project is a simulation project about concurrency and resource sharing in C, where multiple coders sit around a circular co-working table and compete for limited USB dongles so they can compile their quantum code before burning out.

In my perspective, the main objective of this project was to give us the opportunity to work directly with POSIX threads (`pthreads`), mutexes, and condition variables in a real-time environment, making sure threads coordinate safely without data races, deadlocks, or starvation. Since each coder needs two dongles (left and right) to compile and there are as many dongles as coders, every dongle has to manage its own waiting line of coders.

In my case, I implemented an independent min-heap priority queue inside each dongle structure so that when multiple coders request the same dongle, access is granted according to the chosen scheduler: **FIFO** (`fifo`, First In First Out based on arrival timestamp) or **EDF** (`edf`, Earliest Deadline First based on each coder's burnout deadline `last_compile_start + time_to_burnout`), while also respecting the mandatory `dongle_cooldown` after every release and stopping cleanly through a separate monitor thread.


## Instructions

Firstly dear evaluator, please proceed in compiling the project using the `Makefile` at the root of the repository, which compiles all `.c` files with `-Wall -Wextra -Werror -pthread`:

```bash
make
```

If you wish to clean the object files or recompile the binary from scratch, you may use the standard Makefile rules:

```bash
make clean
make fclean
make re
```

Great! Now we may initialize the program by passing the 8 mandatory arguments in the exact order required by the subject:

```bash
./codexion <number_of_coders> <time_to_burnout> <time_to_compile> <time_to_debug> <time_to_refactor> <number_of_compiles_required> <dongle_cooldown> <scheduler>
```

## Blocking cases handled

- **Deadlock Prevention (Circular Wait)**: If every coder grabbed their left dongle at the exact same moment, everyone would wait forever for their right dongle. To break this circular wait condition, even-numbered coders (`coder->id % 2 == 0`) request their `right_hand` dongle first and `left_hand` second, while odd-numbered coders request their `left_hand` dongle first and `right_hand` second.

- **Single-Coder Edge Case**: When `number_of_coders == 1`, `first` and `second` point to the exact same dongle. After taking that single dongle, `compiling_and_debug` detects `second == first`, waits until `thread_should_stop` triggers upon burnout, releases the dongle, and exits without hanging.

- **Starvation Prevention**: Under `edf`, each dongle's min-heap orders waiting coders by their burnout deadline (`last_compile_start + time_to_burnout`), with `coder_id` as a tie-breaker so the policy stays deterministic. Whenever a coder enters `waithing_dongle` after adding a request to the queue, it broadcasts on `dongle->cond` so the queue head is re-evaluated right away.

- **Cooldown Enforcement**: Whenever a coder finishes compiling and calls `release_dongle`, `dongle->cooldown_timer` is set to `get_current_time() + cooldown_duration`. The coder at the front of the min-heap uses `pthread_cond_timedwait` until that exact timestamp passes, preventing busy-waiting and making sure no dongle is taken early.

- **Precise Burnout Detection & Thread Wake-up**: A dedicated `monitor` thread checks every `1000` microseconds via `burned_check_comp_counter` if any coder reached `time_to_burnout` or if all coders finished `number_of_compiles_required`. As soon as either happens, it updates the stop flag under `state_mutex` and calls `wake_all_coders` to broadcast on every dongle's condition variable so no thread stays stuck sleeping.

- **Log Serialization**: Every output line goes through `datas_and_mutexes->message` inside `print_coder_status` so two threads never mix messages on the same line, and `print_coder_status` double-checks `thread_should_stop` inside the mutex so nothing is printed after `"burned out"`.

## Thread synchronization mechanisms

- **Per-Dongle Mutex & Condition Variable (`dongle->mutex` and `dongle->cond`)**: Each `t_dongle` has its own `pthread_mutex_t` protecting `is_available`, `cooldown_timer`, and its `t_priority` min-heap, paired with a `pthread_cond_t` (`dongle->cond`) acting as the waiting list where sleeping coder threads wait via `pthread_cond_wait` or `pthread_cond_timedwait` until it is their turn and the cooldown has finished.

- **Shared State Mutex (`simulation_data->state_mutex`)**: Protects shared simulation flags (`stop_simulation`, `compiles_required_completed`) and coder telemetry (`last_compile_start`, `compilations_made`, `status`) so the `monitor` thread can safely read them while coder threads update their progress without data races.

- **Message Mutex (`simulation_data->message`)**: Serializes all `printf` calls to standard output so timestamps and coder state transitions remain clean and atomic.

- **No Global Mutable Variables**: Every struct, array, mutex, and condition variable is heap-allocated during setup and passed explicitly through pointers (`t_simulation *` and `t_coder *`).


## Project Making (Chronological Program Flow)

### 1. Arguments Parsing (`arguments_checkers.c`)

To validate the user input and build the configuration struct (`t_simulation`) before starting any threads, I created the following functions in chronological order:

**`struct_and_check`**: Main entry point called by `main`. It checks that `argc == 9`, calls `validation_long_args` and `valid_scheduler`, and returns the filled `t_simulation` struct (or `NULL` if anything is invalid).

**`validation_long_args`**: Allocates a 7-element `long` array and loops through `argv[1]` to `argv[7]`, calling `is_valid_arg` on each input.

**`is_valid_arg`**: Verifies that each string contains only valid digits up to `INT_MAX`, and enforces that `number_of_coders` (`idx == 0`), `time_to_burnout` (`idx == 1`), and `number_of_compiles_required` (`idx == 5`) are strictly greater than `0`.

**`valid_scheduler`**: Checks `argv[8]` and returns `4` for `"fifo"`, `3` for `"edf"`, or `0` if an invalid scheduler name was given.

**`arguments_structure_filling`**: Allocates `t_simulation` and stores all validated numbers and the scheduler code so it can be shared cleanly with the threads.

### 2. Memory & Synchronization Initialization (`main.c`, `priority_queue.c`, `utils.c`)

**`main`**: Coordinates the whole lifecycle of the program—calling `struct_and_check`, initializing arrays and structures via `init_coders_queue_dongles`, and launching/joining all threads and cleaning up memory via `init_sim_threads`.

**`init_coders_queue_dongles`**: Allocates the dongle and coder arrays, initializes each priority queue, dongle, and coder struct, links each coder's `left_hand` and `right_hand` (`(i + 1) % number_of_coders`), sets initial `last_compile_start` timestamps, and calls `init_simulation`.

**`dongles_array_malloc` & `coders_array_malloc`**: Allocate the pointer arrays `t_dongle **` and `t_coder **` sized to `number_of_coders`.

**`get_current_time`**: Uses `gettimeofday()` to return the current time in milliseconds; used throughout setup and simulation for timestamps, cooldowns, and deadlines.

**`init_priority_queue`**: Allocates a `t_priority` min-heap struct and its internal `t_request` array for each individual dongle.

**`init_dongle_struct`**: Allocates a `t_dongle`, initializes its `mutex` and `cond`, sets `is_available = true`, and attaches its priority queue.

**`init_coder_struct`**: Allocates each `t_coder` with its 1-based `id` (`i + 1`) and initial zeroed counters.

**`init_simulation`**: Initializes `message` and `state_mutex` on `t_simulation`, attaches `coders` and `dongles`, records `starting_time`, and sets initial stop flags to `false` before any thread is spawned.

**`init_sim_threads`**: Attaches `simulation_data` to each coder, spawns all coder threads (`simulation`) and the `monitor` thread via `pthread_create`, waits for them with `pthread_join`, and calls `free_all`.

### 3. Simulation Loop, Priority Heap & Arbitration (`simulation.c`, `compiling_and_debug.c`, `simulation_dongle_utils.c`, `simulation_utils.c`, `priority_queue.c`, `utils_prints.c`)

**`simulation`**: The routine run by each coder thread created via `pthread_create`. It assigns `first` and `second` dongles based on whether `coder->id` is even or odd and calls `compile_debug_refractor`.

**`compile_debug_refractor`**: Loops while `!thread_should_stop(datas_and_mutexes)`, running `compiling_and_debug`, sleeping for `time_to_debug`, updating and printing the refactoring status (`coder_status_update` and `print_coder_status`), and sleeping for `time_to_refactor`.

**`thread_should_stop`**: Locks `state_mutex` and checks whether `stop_simulation` or `compiles_required_completed` has been triggered.

**`compiling_and_debug`**: Acquires `first` and `second` dongles via `request_and_take_dongle` (handling the `second == first` single-coder case cleanly), calls `print_and_sleep` to log dongle acquisition and compile, and finishes with `debug_release_dongles`.

**`print_and_sleep`**: Updates the coder's status to compiling (`1`), logs both dongle acquisitions and the `"is compiling"` status via `print_coder_status`, sleeps for `time_to_compile`, and increments `compilations_made` under `state_mutex`.

**`debug_release_dongles`**: Transitions the coder's status to debugging (`2`) and prints it via `print_coder_status` before calling `release_dongle` on both `first` and `second` with `dongle_cooldown` so logs appear in the exact required order.

**`request_and_take_dongle` & `valid_key`**: Locks `dongle->mutex`, computes the coder's priority key via `priority_key` under `state_mutex` (validating it with `valid_key`), inserts the request into the dongle's min-heap via `add_request`, waits in `waithing_dongle`, and pops itself from the heap via `pop_request` before claiming the dongle (`is_available = false`).

**`waithing_dongle` & `ms_to_timespec`**: Broadcasts on `dongle->cond` and sleeps via `pthread_cond_timedwait` (converting `cooldown_timer` with `ms_to_timespec` when the coder is at index `0` waiting for cooldown) or `pthread_cond_wait` until the dongle is available, the coder is at the root of the heap, and cooldown has passed.

**`priority_key`**: Returns `get_current_time()` for FIFO (`4`) or `coder->last_compile_start + time_to_burnout` for EDF (`3`).

**`add_request`, `is_highter_priority` & `swap_coders`**: Insert a new `t_request` into the min-heap and bubble it up while comparing `priority_key` (breaking ties by smaller `coder_id`).

**`pop_request`**: Pops the highest-priority coder at index `0` once the dongle is granted and sifts the remaining elements down to maintain the min-heap order.

**`print_message_dongles`**: Prints `<timestamp> <id> has taken a dongle`.

**`coder_status_update`**: Cycles `coder->status` (`1 -> 2 -> 3 -> 1`) under `state_mutex` and updates `last_compile_start = get_current_time()` whenever status becomes `1` (compiling).

**`print_coder_status`**: Locks `message`, verifies `!thread_should_stop()`, prints the two `"has taken a dongle"` messages when entering status `1`, and prints `<timestamp> <id> is compiling|debugging|refactoring`.

**`release_dongle`**: Locks `dongle->mutex`, sets `cooldown_timer = get_current_time() + cooldown_duration`, sets `is_available = true`, and calls `pthread_cond_broadcast(&dongle->cond)` to wake waiting threads.

### 4. Monitoring & Cleanup (`simulation.c`, `utils_2.c`)

**`monitor` & `burned_check_comp_counter`**: Dedicated supervisor thread that locks `state_mutex` every `1000` microseconds and calls `burned_check_comp_counter` to scan all coders. If `get_current_time() - last_compile_start >= time_to_burnout`, it sets `stop_simulation = true`, unlocks `state_mutex`, prints `<timestamp> <id> burned out` under `message`, and calls `wake_all_coders`. If `burned_check_comp_counter` returns a count equal to `number_of_coders`, `monitor` sets `compiles_required_completed = true` and wakes all threads.

**`wake_all_coders`**: Loops through every dongle, locking `dongle->mutex` and calling `pthread_cond_broadcast(&dongle->cond)` so any sleeping coder threads wake up and exit cleanly.

**`free_all`**: Called at the end of `init_sim_threads` after `pthread_join` finishes for the monitor and all coder threads; destroys every mutex and condition variable and frees all allocated heap memory with zero leaks.


## Resources

- POSIX Threads (`pthreads`) documentation (`pthread_create`, `pthread_mutex_lock`, `pthread_cond_wait`, `pthread_cond_timedwait`, `pthread_cond_broadcast`);

https://www.geeksforgeeks.org/c/multithreading-in-c/ ,

https://medium.com/@akshatarhabib/understanding-threads-in-c-c9feb5e9372a ,

https://medium.com/@e_moreira/fundamentals-of-concurrent-programming-thread-creation-and-management-with-pthreads-fb622d22fc57 ,

https://www.geeksforgeeks.org/linux-unix/condition-wait-signal-multi-threading/ ,

https://cs341.cs.illinois.edu/coursebook/Threads

- Mutexes documentation;

https://medium.com/@sherniiazov.da/mutexes-in-c-ac2b0f1a6d34 ,

https://stackoverflow.com/questions/34524/what-is-a-mutex
(specially the chicken explanation)

- Multiple githubs and blogs of 42 students who did the Philosephers project and the current Codexion project, helping me trought that and conversations;

- Valgrind (`--leak-check=full`, `--tool=helgrind`, `--tool=drd`) and ThreadSanitizer (`-fsanitize=thread`) for race condition and memory leak verification;

- Reddit and Stack Overflow for specific POSIX condition variable and `gettimeofday` edge cases as well as other questions that arised during the making of this project;

- Gemini as helper for concepts explanations;
