NAME		= codexion

CC			= cc
CFLAGS		= -Wall -Wextra -Werror -pthread -g
RM			= rm -f

# Default test arguments:
# <coders> <time_to_burnout> <time_to_compile> <time_to_debug> <time_to_refactor> <compiles_required> <cooldown> <scheduler>
ARGS		?= 4 800 200 200 200 5 10 edf

SRCS		= main.c \
			  arguments_checkers.c \
			  priority_queue.c \
			  simulation.c \
			  simulation_utils.c \
			  simulation_dongle_utils.c \
			  compiling_and_debug.c \
			  utils.c \
			  utils_2.c \
			  utils_prints.c

OBJS		= $(SRCS:.c=.o)
HEADERS		= codexion.h

all: $(NAME)

lint: 

$(NAME): lint $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJS)

fclean: clean
	$(RM) $(NAME)

re: fclean all

# --- Concurrency & Memory Checkers ---

valgrind: $(NAME)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(NAME) $(ARGS)

helgrind: $(NAME)
	valgrind --tool=helgrind --history-level=full ./$(NAME) $(ARGS)

drd: $(NAME)
	valgrind --tool=drd --check-stack-var=yes ./$(NAME) $(ARGS)

check_all: valgrind helgrind drd

.PHONY: all clean fclean re valgrind helgrind drd check_all