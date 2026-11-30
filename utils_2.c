#include "codexion.h"




void free_all(t_priority *priority_queue,
              t_dongle **dongles_array,
              t_coder **coders_array,
              t_arguments *input_argmts)
{
    // mutexes and cond need to be destroyed
    // before freeing the structs, to not leave
    // any memory alocation left/ cleans up kernel
    // bookeping
    int i;
    i = 0;

    while(i < input_argmts->number_of_coders)
    {
        pthread_cond_destroy(&dongles_array[i]->cond);
        pthread_mutex_destroy(&dongles_array[i]->mutex);
        i++;
    }
    free(priority_queue);
    free(dongles_array);
    free(coders_array);
}


void	wake_all_coders(t_simulation *simulation_data)
{
	int	i;

	i = 0;
	while (i < simulation_data->args->number_of_coders)
	{
		pthread_mutex_lock(&simulation_data->dongles[i]->mutex);
		pthread_cond_broadcast(&simulation_data->dongles[i]->cond);
		pthread_mutex_unlock(&simulation_data->dongles[i]->mutex);
		i++;
	}
}