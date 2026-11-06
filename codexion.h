#ifndef CODEXION_H
# define CODEXION_H

# include <unistd.h>
# include <stdlib.h>
# include <stdio.h>
# include <pthread.h>
# include <sys/time.h>
# include <limits.h>
# include <stdbool.h>
# include <sys/time.h>


typedef struct s_arguments
{
    int             number_of_coders;
    int             time_to_burnout;
    int             time_to_compile;
    int             time_to_debug;
    int             time_to_refactor;
    int             number_of_compiles_required;
    int             dongle_cooldown;
    int             scheduler;
} t_arguments;


typedef struct s_coder_thread
{
    bool            burned_out;
    int             id;
    int             status;
    int             compilations_made;
    // do i need thread_starting_time ? for what ?
    long            thread_starting_time;
    long            last_compile_start;
    long            coder_priority_key;
    pthread_mutex_t *right_hand;
    pthread_mutex_t *left_hand;
    pthread_mutex_t message;
} t_coder;


// get's the info from the coder thread
// when it requests doongles
typedef struct s_request
{
    int             coder_id;
    // key value (arrival timestam for fifo)
    // (burnout deadline for edf)
    long            priority_key;
}t_request;


typedef struct s_priority
{
    // Dynamic array storing elements
    t_request       *coders_priority_queue;
    // current number of waithing coders
    int             size;
    // maximum allocated capacity/ number of coders
    int             capacity;
}t_priority;


typedef struct s_dongle
{
    pthread_mutex_t mutex;
    long            cooldown_timer;
    bool            is_available;
    t_priority      *coders_priority_queue;

}t_dongle;

t_arguments         *arguments_structure_filling(int *int_arguments, int scheduler);
t_priority          *init_priority_queue(int number_of_coders);
void                swap_coders(t_request *a, t_request *b);
void                add_request(t_priority *queue, int coder_id, long coder_priority_key);
int                 *validation_int_args(int argc, char **argv);
int                 valid_scheduler(char *scheduler);
long                get_current_time(void);

#endif