#include "codexion.h"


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