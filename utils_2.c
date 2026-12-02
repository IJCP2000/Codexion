#include "codexion.h"


void    free_all(t_simulation *simulation_data,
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

    pthread_mutex_destroy(&simulation_data->state_mutex);
    pthread_mutex_destroy(&simulation_data->message);
    free(simulation_data);
    while(i < input_argmts->number_of_coders)
    {
        pthread_cond_destroy(&dongles_array[i]->cond);
        pthread_mutex_destroy(&dongles_array[i]->mutex);
        free(dongles_array[i]->coders_priority_queue->coders_priority_queue);
        free(dongles_array[i]->coders_priority_queue);
        free(dongles_array[i]);
        free(coders_array[i]);
        i++;
    }
    free(input_argmts);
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
// check this right way and find a way to make it work
int    thread_stop_and_release_dongle(t_coder *coder)
{
    if(thread_should_stop(coder->datas_and_mutexes))
    {
        release_dongle(coder->right_hand,
                       coder->datas_and_mutexes->args->dongle_cooldown);
        release_dongle(coder->left_hand,
                       coder->datas_and_mutexes->args->dongle_cooldown);
                   
    }
}