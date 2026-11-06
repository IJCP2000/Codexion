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
int *validation_int_args(char **argv)
{
    int i;
    i = 0;
    int *int_arguments;

    int_arguments = malloc(sizeof(int) * 7);
    if (!int_arguments)
        return NULL;

    while (i < 7)
    {
        int_arguments[i] = atoi(argv[i + 1]);
        if (int_arguments[i] <= 0 && argv[i + 1][0] != '0')
        {
            free(int_arguments);
            return NULL;
        }
        i++;
    }

    return (int_arguments);
}

// scheduler validator
int valid_scheduler(char *scheduler)
{
    int i;
    char *fifo;
    char *edf;
    size_t check;

    i = 0;
    check = 0;
    fifo = "fifo";
    edf = "edf";

    while((scheduler[i] != '\0'))
    {
        if ((scheduler[i] == fifo[i]) || (scheduler[i] == edf[i]))
            check++;
        i++;
    }
    if (check == strlen(fifo))
        return 4;

    if (check == strlen(edf))
        return 3;

    return (NULL);
}

// helper function for arguments chekers
// main input arguments checker function
t_arguments *struct_and_check(int argc, char **argv)
{
    int scheduler;
    int *int_args;
    t_arguments *args;

    scheduler = 0;

    if (argc != 9)
    {
        printf("Error: Not enought arguments to initialize program.");
        return (NULL);
    }

    int_args = validation_int_args(argv);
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