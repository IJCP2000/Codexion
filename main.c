#include "codexion.h"


// allocate memory for dongles_array
t_dongle **dongles_array_malloc(t_arguments *input_argmts)
{
    t_dongle **dongles_array;

    dongles_array = malloc(sizeof(t_dongle *) * input_argmts->number_of_coders);
    if(!dongles_array)
    {
        free(input_argmts);
        return (NULL);
    }
    return(dongles_array);
}

// allocate memory for coders_array
t_coder **coders_array_malloc(t_arguments *input_argmts)
{
    t_coder **coders_array;

    coders_array = malloc(sizeof(t_coder *) * input_argmts->number_of_coders);
    if(!coders_array)
    {
        free(input_argmts);
        return (NULL);
    }
    return(coders_array);
}

// if scheduler = 3 is def
// if scheduler = 4 is fifo
int main(int argc, char **argv)
{
    t_arguments *input_argmts;
    t_priority *priority_queue;
    t_dongle **dongles_array;
    t_coder **coders_array;
    t_simulation *simulation_data;
    pthread_t   thread_monitor;
    long starting_time;
    int i;
    i = 0;

    // will probably need to check this once again
    input_argmts = struct_and_check(argc, argv);
    if(!input_argmts)
        return(1);

    dongles_array = dongles_array_malloc(input_argmts);
    coders_array = coders_array_malloc(input_argmts);
    // stores when the program has been started
    starting_time = get_current_time();

    // initialization and consequently memory allocation
    // for dongle & coders structs;
    // evertyhing needs to be firstly init before
    //atributing to left & right hand of coders dongles
    // else segfault as coder will try to get a
    //priority queue from dongles_array who hasnt been init yet
    while(i < input_argmts->number_of_coders)
    {
        // I can't pass the same priority queue to all doongles
        // as it mentions in the subject
        // "Each individual dongle must track its own
        // independent waiting line of coders contending for that specific dongle"
        priority_queue = init_priority_queue(input_argmts->number_of_coders);
        dongles_array[i] = init_dongle_struct(priority_queue);
        // initialization of coder threads
        coders_array[i] = init_coder_struct(i);
        // positions of the dongles given in subject;
        i++;
    }
    i = 0;
    while(i < input_argmts->number_of_coders)
    {
        coders_array[i]->left_hand = dongles_array[i];
        coders_array[i]->right_hand = dongles_array[(i + 1) % input_argmts->number_of_coders];
        // "If a coder did not start compiling within
        // time_to_burnout milliseconds since the beginning
        // of their last compile or the beginning of the simulation,
        // they burn out."
        coders_array[i]->last_compile_start = starting_time;
        i++;
    }

    simulation_data = init_simulation(input_argmts, coders_array,
                                      dongles_array, starting_time);
    i = 0;
    while(i < input_argmts->number_of_coders)
    {
        coders_array[i]->datas_and_mutexes = simulation_data;
        pthread_create(&coders_array[i]->thread_id, NULL,
                       simulation, coders_array[i]);
        i++;
    }
    pthread_create(&thread_monitor, NULL, monitor, simulation_data);
    pthread_join(thread_monitor, NULL);
    i = 0;
    while(i < input_argmts->number_of_coders)
    {
        pthread_join(coders_array[i]->thread_id, NULL);
        i++;
    }
    // Initialize the coder threads
    free_all(simulation_data, dongles_array, coders_array, input_argmts);
    return (0);
}
