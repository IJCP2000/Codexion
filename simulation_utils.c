#include "codexion.h"


long priority_key(int scheduler, t_coder *coder,
                  t_simulation    *datas_and_mutexes)
{
    if (scheduler == 3)
        return(get_current_time());
    else if (scheduler == 4)
        return((coder->last_compile_start) +(
                datas_and_mutexes->args->time_to_burnout));
    return (NULL);
}

void request_and_take_dongle(t_coder *coder, t_dongle *dongle)
{
    long key;
    t_simulation *datas_and_mutexes;
    int scheduler;
    scheduler = coder->datas_and_mutexes->args->scheduler;
    datas_and_mutexes = coder->datas_and_mutexes->args;

    key = 0;
    pthread_mutex_lock(&dongle->mutex);
    key = priority_key(scheduler, coder, coder->datas_and_mutexes);
    add_request(dongle->coders_priority_queue, coder->id, key);

    while ((dongle->is_available == true) &&
        (coder->id)== &dongle->coders_priority_queue[0]
        && (get_current_time() >= dongle->cooldown_timer))
    {

    }

    pthread_mutex_unlock(&dongle->mutex);
}