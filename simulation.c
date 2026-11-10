#include "codexion.h"

// create a function Monitor to check if
// any coder is burned_out
int *monitor(t_simulation *data)
{
    int i;
    long present_time;

    i = 0;
    present_time = 0;

    if (pthread_mutex_init(data->message, NULL))
        return (NULL);
    
    while (i < sizeof(coders_array))
    {
        if (coders_array[i]->burned_out == true)
        {
            pthread_mutex_lock(&is_dead);
            present_time = get_current_time() - starting_time; 
            printf("%ld %d burned out\n", present_time, i);
            pthread_mutex_unlock(&is_dead);
            return (NULL);
        }
    }
    return (0);
}

// import both arrays of coders and dongles
void simulation(t_dongle **dongles_array, t_coder **coders_array,
                long starting_time)
{
    while(1)
    {

    }
}
// if (!monitor)
//      return NULL;