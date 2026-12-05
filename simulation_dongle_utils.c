#include "codexion.h"

bool thread_should_stop(t_simulation *datas_and_mutexes)
{
    bool should_stop;
    should_stop = false;

    pthread_mutex_lock(&datas_and_mutexes->state_mutex);
    if ((datas_and_mutexes->stop_simulation == true) ||
    (datas_and_mutexes->compiles_required_completed == true))
    {
        should_stop = true;
    }
    pthread_mutex_unlock(&datas_and_mutexes->state_mutex);
    return (should_stop);
}

//pthread_cond_timedwait is a C library function whose 3rd parameter
//strictly requires a const struct timespec * split into two fields:
// tv_sec (whole seconds) and tv_nsec (nanoseconds, 0 to 999,999,999)
static struct timespec  ms_to_timespec(long time_in_ms)
{
    struct timespec ts;

    ts.tv_sec = time_in_ms / 1000;
    ts.tv_nsec = (time_in_ms % 1000) * 1000000L;
    return (ts);
}

//3 = edf, 4 =fifo
long priority_key(int scheduler, t_coder *coder,
                  t_simulation    *datas_and_mutexes)
{
    if (scheduler == 4)
        return(get_current_time());
    else if (scheduler == 3)
        return((coder->last_compile_start) +(
                datas_and_mutexes->time_to_burnout));
    return (0);
}

// basically the thread is put to "sleep"
// to not consume more CPU until the dongle cooldown is finished
// pthread_cond_timedwait will awake thread when it's time
// finally comes & will not of course enter while
void	waithing_dongle(t_coder *coder,
		t_simulation *datas_and_mutexes,
		t_dongle *dongle)
{
	struct timespec ts;

	pthread_cond_broadcast(&dongle->cond);
	while (!thread_should_stop(datas_and_mutexes)
            && (dongle->is_available != true
            ||(coder->id)!= dongle->coders_priority_queue->coders_priority_queue[0].coder_id
            || get_current_time() < dongle->cooldown_timer))
    {
        if ((dongle->is_available == true)
            &&((coder->id)== dongle->coders_priority_queue->coders_priority_queue[0].coder_id))
            {
                ts = ms_to_timespec(dongle->cooldown_timer);
                pthread_cond_timedwait(&dongle->cond, &dongle->mutex, &ts);
            }
        // thread is not next in line or another thread has the doongle
        else
            pthread_cond_wait(&dongle->cond, &dongle->mutex);
    }
}
bool	valid_key(t_simulation *datas_and_mutexes,
		t_dongle *dongle, long key)
{
	if (key == 0)
    {
        datas_and_mutexes->stop_simulation = true;
        pthread_mutex_unlock(&datas_and_mutexes->state_mutex);
        pthread_mutex_unlock(&dongle->mutex);
        return (false);
    }
	return (true);
}

bool    request_and_take_dongle(t_coder *coder, t_dongle *dongle)
{
    long key;
    t_simulation *datas_and_mutexes;

    datas_and_mutexes = coder->datas_and_mutexes;
    pthread_mutex_lock(&dongle->mutex);
    pthread_mutex_lock(&datas_and_mutexes->state_mutex);
    key = priority_key(datas_and_mutexes->scheduler, coder, datas_and_mutexes);
    if (!valid_key(datas_and_mutexes, dongle, key))
		return (false);
    pthread_mutex_unlock(&datas_and_mutexes->state_mutex);
    add_request(dongle->coders_priority_queue, coder->id, key);
	waithing_dongle(coder, datas_and_mutexes, dongle);
    if(!thread_should_stop(datas_and_mutexes))
    {
        pop_request(dongle->coders_priority_queue);
        dongle->is_available = false;
        pthread_mutex_unlock(&dongle->mutex);
        return (true);
    }
    pthread_mutex_unlock(&dongle->mutex);
    return (false);
}
