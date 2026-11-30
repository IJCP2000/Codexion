#include "codexion.h"

/*
long valid_number(long n)
{
    if (n > 0)
    {
        // returns true
        return 1;
    }
    // returns false
    return 0;
}
*/

// filling of the init arguments struct
// this is done bc a thread can only
// accept one single pointer argmt
t_arguments *arguments_structure_filling(int *int_arguments, int scheduler)
{
    // 3 = edf, 4 = fifo
    if(scheduler != 3 && scheduler != 4)
    {
        printf("Error: Invalid Scheduler given as argument.");
        return(NULL);
    }

    if (int_arguments == NULL)
        return(NULL);
    
    t_arguments *variables = malloc(sizeof(t_arguments));
    if(!variables)
        return(NULL);

    variables->number_of_coders = int_arguments[0];
    variables->time_to_burnout = int_arguments[1];
    variables->time_to_compile = int_arguments[2];
    variables->time_to_debug = int_arguments[3];
    variables->time_to_refactor = int_arguments[4];
    variables->number_of_compiles_required = int_arguments[5];
    variables->dongle_cooldown = int_arguments[6];
    variables->scheduler = scheduler;

    return variables;
}

// int args checker of validation
long    *validation_long_args(char **argv)
{
    int i;
    i = 0;
    long *long_arguments;

    long_arguments = malloc(sizeof(long) * 7);
    if (!long_arguments)
        return NULL;

    while (i < 7)
    {
        long_arguments[i] = atoi(argv[i + 1]);
        if (long_arguments[i] <= 0 && argv[i + 1][0] != '0')
        {
            free(long_arguments);
            printf("An invalid long argument was given\n");
            return NULL;
        }
        i++;
    }
    return (long_arguments);
}

// scheduler validator
int valid_scheduler(char *scheduler)
{
    if(strcmp(scheduler, "fifo") == 0)
        return (4);
    if(strcmp(scheduler, "edf") == 0)
        return (3);
    return (0);
}

// helper function for arguments chekers
// main input arguments checker function
t_arguments *struct_and_check(int argc, char **argv)
{
    int scheduler;
    long    *long_args;
    t_arguments *args;

    scheduler = 0;

    if (argc != 9)
    {
        printf("Error: Not enought arguments to initialize program.");
        return (NULL);
    }

    long_args = validation_long_args(argv);
    scheduler = valid_scheduler(argv[8]);
    if (long_args == NULL || scheduler == 0)
    {
        printf("Error: Invalid argument given during input.\n");
        free(long_args);
        return (NULL);
    }

    args = arguments_structure_filling(long_args, scheduler);
    free(long_args);
    return (args);
}

/*
int main(void)
{
    int result;
    result = 0;

    result = valid_number(-479);
    printf("%d", result);
}
*/
/*
int main(void)
{   
    char *test_1;
    test_1 = "fifo";

    int result;
    result = 0;

    result = valid_scheduler(test_1);
    printf("%d", result);

    return 0;
}
*/