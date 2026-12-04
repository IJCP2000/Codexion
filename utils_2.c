/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils_2.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ide-carv <ide-carv@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 23:03:37 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/04 23:03:48 by ide-carv         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
mutexes and cond need to be destroyed
before freeing the structs, to not leave
any memory alocation left/ cleans up kernel
bookeping
*/
void	free_all(t_simulation *simulation_data,
				t_dongle **dongles_array,
				t_coder **coders_array)
{
	int	i;

	i = 0;
	pthread_mutex_destroy(&simulation_data->state_mutex);
	pthread_mutex_destroy(&simulation_data->message);
	while (i < simulation_data->number_of_coders)
	{
		pthread_cond_destroy(&dongles_array[i]->cond);
		pthread_mutex_destroy(&dongles_array[i]->mutex);
		free(dongles_array[i]->coders_priority_queue->coders_priority_queue);
		free(dongles_array[i]->coders_priority_queue);
		free(dongles_array[i]);
		free(coders_array[i]);
		i++;
	}
	free(dongles_array);
	free(coders_array);
	free(simulation_data);
}

/*
basically wake all the threads that may be sleeping,
so all their mutexes can be closed, and then destroyed
and alocaation memory freed to end the program
*/
void	wake_all_coders(t_simulation *simulation_data)
{
	int	i;

	i = 0;
	while (i < simulation_data->number_of_coders)
	{
		pthread_mutex_lock(&simulation_data->dongles[i]->mutex);
		pthread_cond_broadcast(&simulation_data->dongles[i]->cond);
		pthread_mutex_unlock(&simulation_data->dongles[i]->mutex);
		i++;
	}
}
