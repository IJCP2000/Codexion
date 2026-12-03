#include "codexion.h"


void    release_dongle(t_dongle *dongle, long cooldown_duration)
{
    pthread_mutex_lock(&dongle->mutex);
    dongle->cooldown_timer = get_current_time() + cooldown_duration;
    dongle->is_available = true;
    // awakes the waithing threads in priority list fot the dongle
    // in question
    pthread_cond_broadcast(&dongle->cond);
    pthread_mutex_unlock(&dongle->mutex);
}

// code->status(int): 1-> compiling, 2-> debugging, 3-> refracturing
int    coder_status_update(t_coder *coder, t_simulation *datas_and_mutexes)
{
    int coder_status;
    coder_status = 0;

    pthread_mutex_lock(&datas_and_mutexes->state_mutex);
    if (coder->status + 1 == 4)
        coder->status = 1;
    else
        coder->status += 1;
    if (coder->status == 1)
    {
        coder->last_compile_start = get_current_time();
        //print_coder_status(datas_and_mutexes, coder);
        coder->compilations_made += 1;
    }
    //else
        //print_coder_status(datas_and_mutexes, coder);
    coder_status = coder->status;
    pthread_mutex_unlock(&datas_and_mutexes->state_mutex);
    return(coder_status);
}

// if it returns false thread_should_stop was activated
// program should proceed to close
bool    compiling_simulation(t_coder *coder, t_simulation *datas_and_mutexes,
                             int status)
{
    t_dongle *first;
    t_dongle *second;

    if (coder->id % 2 == 0)
    {
        first = coder->right_hand;
        second = coder->left_hand;
    }
    else
    {
        first = coder->left_hand;
        second = coder->right_hand;
    }
    if(!request_and_take_dongle(coder, first))
        return(false);
    print_message_dongles(datas_and_mutexes, coder);
    // 1 coder case, the 2 hands try to reach the same dongle
    if(second = first)
    {
        while(!thread_should_stop(coder->datas_and_mutexes))
            sleep(1000);
        release_dongle(first, 0);
        return(false);
    }
    if(!request_and_take_dongle(coder, second))
    {
        release_dongle(first, 0);
        return (false);
    }
    print_message_dongles(datas_and_mutexes, coder);
    status = coder_status_update(coder, datas_and_mutexes);
    print_coder_status(datas_and_mutexes, coder, status);
    usleep(datas_and_mutexes->args->time_to_compile * 1000);
    release_dongle(first,
        datas_and_mutexes->args->dongle_cooldown);
    release_dongle(second,
        datas_and_mutexes->args->dongle_cooldown);
    return (true);
}
