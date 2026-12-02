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