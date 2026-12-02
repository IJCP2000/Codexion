#include "codexion.h"

void    print_message_dongles(t_simulation *datas_and_mutexes, t_coder *coder)
{
    pthread_mutex_lock(&datas_and_mutexes->message);
    printf("%ld %d has taken a dongle\n",
           get_current_time() - datas_and_mutexes->starting_time,
           coder->id);
    pthread_mutex_unlock(&datas_and_mutexes->message);
}

void    print_coder_status(t_simulation *datas_and_mutexes, t_coder *coder)
{
    char *coder_status;

    if(coder->status == 1)
        coder_status = "compiling";
    else if(coder->status == 2)
        coder_status = "debugging";
    else if(coder->status == 3)
        coder_status = "refactoring";
    else if(coder->status == 0)
    {
        printf("print_coder_status function shouldn't be reachable"
               "if coder->status == 0\n");
        return ;
    }
    if (!thread_should_stop(datas_and_mutexes))
    {
        pthread_mutex_lock(&datas_and_mutexes->message);
        printf("%ld %d is %s\n",
                get_current_time() - datas_and_mutexes->starting_time,
                coder->id, coder_status);
        pthread_mutex_unlock(&datas_and_mutexes->message);
    }
}
