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
        return;
    }

    args = arguments_structure_filling(int_args, scheduler);
    free(int_args);
    return (args);
}

// if scheduler = 3 is def
// if scheduler = 4 is fifo
int main(int argc, char **argv)
{
    t_arguments *input_argmts;
    int i;
    i = 0;

    if (argc != 9)
    {
        printf("Error: Not enought arguments to initialize program.");
        return (1);
    }
    // will probably need to check this once again
    input_argmts = struct_and_check(argc, argv);
    // initialize priority list and each coder thread

    while(i < input_argmts->number_of_coders)
    // Initialize the coder threads
    // create the doongles
    // Initialize the priority queue
}