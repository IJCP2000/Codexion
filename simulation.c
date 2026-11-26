#include "codexion.h"

// create a function Monitor to check if
// any coder is burned_out
// checks the full coders_array
void *monitor(void *arg)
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
        while (i < simulation_data->args->number_of_coders)
        {
            // calculation to see if expected timed to burn out as
            // been reached
            if (get_current_time() - simulation_data->coders[i]->last_compile_start
                >= simulation_data->args->time_to_burnout)
            {
                simulation_data->stop_simulation = true;
                pthread_mutex_lock(&simulation_data->message);
                //time_stamp = get_current_time() - data->starting_time; 
                printf("%ld %d burned out\n", get_current_time() - simulation_data->starting_time,
                                                simulation_data->coders[i]->id);
                pthread_mutex_unlock(&simulation_data->message);
                return(NULL);
            }
            if (simulation_data->coders[i]->compilations_made == true)
                finished_comp += 1;
            i++;
        }
        if (simulation_data->coders[i]->compilations_made
            >= simulation_data->args->number_of_compiles_required)
            simulation_data->compiles_required_completed = true;
        wake_all_coders(simulation_data);
        pthread_mutex_unlock(&simulation_data->state_mutex);
        usleep(1000);
    }
}

void *simulation(void *arg)
{
    t_coder *coder;
    t_simulation    *datas_and_mutexes;
    int scheduler;

    // specific coder id
    coder = (t_coder *)arg;
    // the struct which contains the mutexes &
    // varaiables such as stop_simulation and
    // compiles_required_completed
    datas_and_mutexes = coder->datas_and_mutexes;
    scheduler = datas_and_mutexes->args->scheduler;

    while(1)
    {
        
    }


}
/*
// import both arrays of coders and dongles
void simulation_loop(t_simulation *simulation_data)
{
    int i;
    // array where the coders ids that have already surpassed
    // number_of_compiles_required are stored
    int *compiles_required;
    compiles_required = malloc(simulation_data->args->number_of_coders);
    if(!compiles_required)
        return  (NULL);
    i = 0;

    // need to create an helper function for the threads "actions"
    // loop trough it continuasly until a coder buns out or 
    // compiles required is reached by all
    while(1)
    {
        // to wrap the index back around when it goes past the end or before the start
        if (i > simulation_data->args->number_of_coders)
            i = (i + 1) % (simulation_data->args->number_of_coders);
        if ((simulation_data->stop_simulation == true) || 
    (simulation_data->compiles_required_completed == true))
        break;

    }

    free(compiles_required);
}
// if (!monitor)
//      return NULL;
*/