/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ide-carv <ide-carv@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/05 20:15:47 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/05 20:15:47 by ide-carv         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <unistd.h>
# include <stdlib.h>
# include <stdio.h>
# include <string.h>
# include <pthread.h>
# include <sys/time.h>
# include <limits.h>
# include <stdbool.h>
# include <sys/time.h>

typedef struct s_coder_thread	t_coder;
typedef struct s_request		t_request;
typedef struct s_priority		t_priority;
typedef struct s_dongle			t_dongle;
typedef struct s_simulation		t_simulation;

typedef struct s_coder_thread
{
	int							id;
	pthread_t					thread_id;
	int							status;
	int							compilations_made;
	long						thread_starting_time;
	long						last_compile_start;
	long						coder_priority_key;
	t_dongle					*right_hand;
	t_dongle					*left_hand;
	t_simulation				*datas_and_mutexes;
}	t_coder;

// get's the info from the coder thread
// when it requests doongles
typedef struct s_request
{
	int							coder_id;
	long						priority_key;
}	t_request;

typedef struct s_priority
{
	// Dynamic array storing elements
	t_request					*coders_priority_queue;
	// current number of waithing coders
	int							size;
	// maximum allocated capacity/ number of coders
	int							capacity;
}	t_priority;

typedef struct s_dongle
{
	pthread_mutex_t				mutex;
	long						cooldown_timer;
	bool						is_available;
	// pthread_cond_t is an operating system waiting list
	// ,a queue of sleeping thread ids, stored in memory
	pthread_cond_t				cond;
	t_priority					*coders_priority_queue;

}	t_dongle;

typedef struct s_simulation
{
	int							number_of_coders;
	long						time_to_burnout;
	long						time_to_compile;
	long						time_to_debug;
	long						time_to_refactor;
	int							number_of_compiles_required;
	long						dongle_cooldown;
	int							scheduler;
	t_coder						**coders;
	t_dongle					**dongles;
	long						starting_time;
	// message mutex
	pthread_mutex_t				message;
	// prevents possible data races
	// if a variable changes at the same time
	// monitor is checking it a error could happen
	// with this mutex that is prevented
	pthread_mutex_t				state_mutex;
	bool						stop_simulation;
	bool						compiles_required_completed;
}	t_simulation;

// arguments_checkers.c
t_simulation			*arguments_structure_filling(long *int_simulation,
							int scheduler);
long					*validation_long_args(char **argv);
int						valid_scheduler(char *scheduler);
t_simulation			*struct_and_check(int argc, char **argv);
// priority_queue.c
t_priority				*init_priority_queue(int number_of_coders);
void					swap_coders(t_request *a, t_request *b);
void					add_request(t_priority *queue, int id,
							long coder_priority_key);
void					pop_request(t_priority *queue);
// utils.c
long					get_current_time(void);
t_dongle				*init_dongle_struct(t_priority *priority_queue);
t_coder					*init_coder_struct(int i);
t_simulation			*init_simulation(t_simulation *input_argmts,
							t_coder **coders_array,
							t_dongle **dongles_array,
							long starting_time);
// utils_2.c
void					free_all(t_simulation *simulation_data,
							t_dongle **dongles_array,
							t_coder **coders_array);
void					wake_all_coders(t_simulation *simulation_data);
// main.c
t_dongle				**dongles_array_malloc(t_simulation *input_argmts);
t_coder					**coders_array_malloc(t_simulation *input_argmts);
void					init_coders_queue_dongles(t_simulation *simulation_data,
							t_dongle **dongles_array,
							t_coder **coders_array,
							t_priority *priority_queue);
void					init_sim_threads(
							t_simulation *simulation_data,
							pthread_t thread_monitor
							);													
// simulation.c
int						burned_check_comp_counter(
							t_simulation *simulation_data);
void					*monitor(void *arg);
void					compile_debug_refractor(t_coder *coder,
							t_simulation *datas_and_mutexes,
							t_dongle *first,
							t_dongle *second);
void					*simulation(
							void *coder
							);												
// simulation_utils.c
bool					thread_should_stop(t_simulation *datas_and_mutexes);
long					priority_key(int scheduler,
							t_coder *coder,
							t_simulation *datas_and_mutexes);
int						coder_status_update(t_coder *coder,
							t_simulation *datas_and_mutexes);
// simulation_dongle_utils.c
bool					request_and_take_dongle(t_coder *coder,
							t_dongle *dongle);
// compiling_and_debug.c
void					release_dongle(t_dongle *dongle,
							long cooldown_duration);
void					debug_release_dongles(t_coder *coder,
							t_dongle *first,
							t_dongle *second, int status);
bool					compiling_and_debug(t_coder *coder,
							t_dongle *first,
							t_dongle *second, int status);
// utils_prints.c
void					print_message_dongles(t_simulation *datas_and_mutexes,
							t_coder *coder);
void					print_coder_status(t_simulation *datas_and_mutexes,
							t_coder *coder, int status);
void					print_and_sleep(t_coder *coder,
							t_simulation *datas_and_mutexes, int status);
#endif