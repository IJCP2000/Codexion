#include "codexion.h"

// create a function Monitor to check if
// any coder is burned_out
// checks the full coders_array
void    *monitor(void *arg)
{
    t_simulation *simulation_data;
    simulation_data = (t_simulation *)arg;
    int i;
    int finished_comp;

    while(1)
    {
        i = 0;
        finished_comp = 0;
        pthread_mutex_lock(&simulation_data->state_mutex);
        // to check all the coders threads and be able to stop
        // once all coder have compiled the required amount
        // of times given during input
        while (i < simulation_data->number_of_coders)
        {
            // calculation to see if expected timed to burn out as
            // been reached
            if (get_current_time() - simulation_data->coders[i]->last_compile_start
                >= simulation_data->time_to_burnout)
            {
                simulation_data->stop_simulation = true;
                pthread_mutex_unlock(&simulation_data->state_mutex);
                pthread_mutex_lock(&simulation_data->message);
                //time_stamp = get_current_time() - data->starting_time; 
                printf("%ld %d burned out\n", get_current_time() - simulation_data->starting_time,
                                                simulation_data->coders[i]->id);
                pthread_mutex_unlock(&simulation_data->message);
                wake_all_coders(simulation_data);
                return (NULL);
            }
            if (simulation_data->coders[i]->compilations_made >=
            simulation_data->number_of_compiles_required)
                finished_comp += 1;
            i++;
        }
        if (finished_comp == simulation_data->number_of_coders)
        {
            simulation_data->compiles_required_completed = true;
            pthread_mutex_unlock(&simulation_data->state_mutex);
            wake_all_coders(simulation_data);
            return (NULL);
        }
        pthread_mutex_unlock(&simulation_data->state_mutex);
        usleep(1000);
    }
}


void    *simulation(void *arg)
{
    t_coder *coder;
    t_simulation    *datas_and_mutexes;
    t_dongle *first;
    t_dongle *second;
    int status;

    coder = (t_coder *)arg;
    // the struct which contains the mutexes &
    // varaiables such as stop_simulation and
    // compiles_required_completed
    datas_and_mutexes = coder->datas_and_mutexes;
    status = 0;
    first = coder->left_hand;
    second = coder->right_hand;

    if (coder->id % 2 == 0)
    {
        first = coder->right_hand;
        second = coder->left_hand;
    }

    while(!thread_should_stop(datas_and_mutexes))
    {
        if(!compiling_simulation(coder, first, second, status))
        {
            return (NULL);
        }
        if(thread_should_stop(datas_and_mutexes))
            return (NULL);
        usleep(datas_and_mutexes->time_to_debug * 1000);
        if(thread_should_stop(datas_and_mutexes))
            return (NULL);
        status = coder_status_update(coder, datas_and_mutexes);
        print_coder_status(datas_and_mutexes, coder, status);
        usleep(datas_and_mutexes->time_to_refactor * 1000);
    }
    return (NULL);
}
