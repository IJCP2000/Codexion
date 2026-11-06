#include "codexion.h"

//create helper function for arguments cheker
//helper function to be used one after the other
// helper function needs to be a t_argument
// so i can then connect everything on main
// if any checker/ an error happens, returns Null
// to main (add in main if Null if returned,
// from helper function, end program and show error message)
t_arguments *struct_and_check(int argc, char **argv)
{
    int scheduler;
    int *int_args;
    t_arguments *args;

    scheduler = 0;

    int_args = validation_int_args(argc, argv);
    scheduler = valid_scheduler(argv[8]);
    if (int_args == NULL || scheduler == NULL)
    {
        printf("Error: Invalid argument given.");
        free(int_args);
        return (NULL);
    }

    args = arguments_structure_filling(int_args, scheduler);
    free(int_args);
    return (args);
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

// if scheduler = 3 is def
// if scheduler = 4 is fifo
int main(int argc, char **argv)
{
    t_arguments *input_argmts;
    t_priority *priority_queue;
    t_dongle **dongles_array;
    t_coder **coders_array;
    long current_time;
    int i;
    i = 0;

    if (argc != 9)
    {
        printf("Error: Not enought arguments to initialize program.");
        return (1);
    }
    // will probably need to check this once again
    input_argmts = struct_and_check(argc, argv);
    if(!input_argmts)
        return(1);

    dongles_array = malloc(sizeof(t_dongle *) * input_argmts->number_of_coders);
    if(!dongles_array)
    {
        free(input_argmts);
        return(1);
    }

    coders_array = malloc(sizeof(t_coder *) * input_argmts->number_of_coders);
    if(!coders_array)
    {
        free(input_argmts);
        return(1);
    }

    current_time = get_current_time();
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
        i++;
    }

    // coders threads loop
    while (1)
    {
        break;
    }

    // Initialize the coder threads
}