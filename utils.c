#include "codexion.h"


// get's the current time in millisecons;
long get_current_time(void)
{
    struct  timeval time;

    if(gettimeofday(&time, NULL) != 0)
        printf("Error: gettimeofday() error.");
    return ((time.tv_sec * 1000) + (time.tv_usec / 1000));
}

t_dongle *init_dongle_struct(t_priority *priority_queue)
{
    t_dongle *dongle_struct;

    dongle_struct = malloc(sizeof(t_dongle));
    if(!dongle_struct)
        return (NULL);

    if(pthread_mutex_init(&dongle_struct->mutex, NULL) != 0)
    {
        free(dongle_struct);
        return (NULL);
    }

    dongle_struct->cooldown_timer = 0;
    dongle_struct->is_available = true;
    dongle_struct->coders_priority_queue = priority_queue;
    return (dongle_struct);
}

t_coder *init_coder_struct(int i)
{
    t_coder *coder_struct;

    coder_struct = malloc(sizeof(t_coder));
    if(!coder_struct)
        return  (NULL);

    if((pthread_mutex_init(&coder_struct->right_hand, NULL) != 0) ||
        (pthread_mutex_init(&coder_struct->left_hand, NULL) != 0) ||
        (pthread_mutex_init(&coder_struct->message, NULL) != 0))
    {
        free(coder_struct);
        return (NULL);
    }

    coder_struct->burned_out = false;
    coder_struct->id = i;
    // Status variable:
    // Initialized = 0, Compilling = 1, Debugging = 2,
    // Refactoring = 3, Waithing = 4;
    coder_struct->status = 0;
    coder_struct->compilations_made = 0;
    coder_struct->thread_starting_time = 0;
    coder_struct->last_compile_start = 0;
    coder_struct->coder_priority_key = 0;
    return(coder_struct);
}
// don't forget to do the calculation
// get_current_time() - thread starting time
// to get the correct time as asked in subjct

// create printing message helper function

// checking threads helper functions