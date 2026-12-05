#include "codexion.h"

void    print_message_dongles(t_simulation *datas_and_mutexes, t_coder *coder)
{
    pthread_mutex_lock(&datas_and_mutexes->message);
    printf("%ld %d has taken a dongle\n",
           get_current_time() - datas_and_mutexes->starting_time,
           coder->id);
    pthread_mutex_unlock(&datas_and_mutexes->message);
}

void    print_coder_status(t_simulation *datas_and_mutexes, t_coder *coder,
                           int status)
{
    char *coder_status;

    if(status == 1)
        coder_status = "compiling";
    else if(status == 2)
        coder_status = "debugging";
    else if(status == 3)
        coder_status = "refactoring";
    else
        return ;

    pthread_mutex_lock(&datas_and_mutexes->message);
    if (!thread_should_stop(datas_and_mutexes))
    {
        printf("%ld %d is %s\n",
                get_current_time() - datas_and_mutexes->starting_time,
                coder->id, coder_status);
    }
    pthread_mutex_unlock(&datas_and_mutexes->message);
}

void	print_and_sleep(t_coder *coder,
						t_simulation *datas_and_mutexes,
						int status)
{
	print_message_dongles(datas_and_mutexes, coder);
	status = coder_status_update(coder, datas_and_mutexes);
	print_coder_status(datas_and_mutexes, coder, status);
	usleep(datas_and_mutexes->time_to_compile * 1000);
	pthread_mutex_lock(&datas_and_mutexes->state_mutex);
	coder->compilations_made += 1;
	pthread_mutex_unlock(&datas_and_mutexes->state_mutex);
}
