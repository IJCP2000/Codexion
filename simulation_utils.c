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
    
}