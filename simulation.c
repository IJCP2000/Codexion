#include "codexion.h"

// create a function Monitor to check if
// any coder is burned_out
void *monitor(t_simulation *simulation_data)
{
    int i;
    //long time_stamp;

    i = 0;
    //time_stamp = 0;

    if (pthread_mutex_init(&simulation_data->message, NULL))
        return (NULL);
    while(1)
    {
        i = 0;
        // to check all the coders threads and be able to stop
        // once all coder have compiled the required amount
        // of times given during input
        while ((i < sizeof(&simulation_data->args->number_of_coders)) && 
               (&simulation_data->compiles_required_completed != true))
        {
            pthread_mutex_lock(&simulation_data->message);
            // calculation to see if expected timed to burn out as
            // been reached
            if (get_current_time() - simulation_data->coders[i]->last_compile_start
                >= simulation_data->args->time_to_burnout)
            {
                //time_stamp = get_current_time() - data->starting_time; 
                printf("%ld %d burned out\n", (get_current_time() - simulation_data->starting_time), i);
                pthread_mutex_unlock(&simulation_data->message);
                return(simulation_data->stop_simulation = true);
            }
            i++;
        }
        usleep(1000);
    }
    return;
}

// import both arrays of coders and dongles
void simulation_loop(t_simulation *simulation_data)
{
    // array where the coders ids that have already surpassed
    // number_of_compiles_required are stored
    int *compiles_required;
    compiles_required = malloc(simulation_data->args->number_of_coders);
    if(!compiles_required)
        return  (NULL);
    
    // need to create an helper function for the threads "actions"
    // loop trough it continuasly until a coder buns out or 
    // compiles required is reached by all
    while(1)
    {

    }

    free(compiles_required);
}
// if (!monitor)
//      return NULL;