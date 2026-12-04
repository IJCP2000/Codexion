/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ide-carv <ide-carv@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 22:50:54 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/04 22:56:18 by ide-carv         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

// get's the current time in millisecons;
long	get_current_time(void)
{
	struct timeval	time;

	if (gettimeofday(&time, NULL) != 0)
		printf("Error: gettimeofday() error.");
	return ((time.tv_sec * 1000) + (time.tv_usec / 1000));
}

t_dongle	*init_dongle_struct(t_priority *priority_queue)
{
	t_dongle	*dongle_struct;

	dongle_struct = malloc(sizeof(t_dongle));
	if (!dongle_struct)
		return (NULL);
	if (pthread_mutex_init(&dongle_struct->mutex, NULL) != 0)
	{
		free (dongle_struct);
		return (NULL);
	}
	if (pthread_cond_init(&dongle_struct->cond, NULL) != 0)
	{
		pthread_mutex_destroy(&dongle_struct->mutex);
		return (NULL);
	}
	dongle_struct->cooldown_timer = 0;
	dongle_struct->is_available = true;
	dongle_struct->coders_priority_queue = priority_queue;
	return (dongle_struct);
}

t_coder	*init_coder_struct(int i)
{
	t_coder	*coder_struct;

	coder_struct = malloc(sizeof(t_coder));
	if (!coder_struct)
		return (NULL);
	coder_struct->id = i + 1;
	coder_struct->status = 0;
	coder_struct->compilations_made = 0;
	coder_struct->thread_starting_time = 0;
	coder_struct->last_compile_start = 0;
	coder_struct->coder_priority_key = 0;
	return (coder_struct);
}

// t_simulation initialization
// so all mutexes exist before any threads start
t_simulation	*init_simulation(t_simulation *simulation_struct,
								t_coder **coders_array,
								t_dongle **dongles_array,
								long starting_time)
{
	if (pthread_mutex_init(&simulation_struct->message, NULL) != 0)
		return (NULL);
	if (pthread_mutex_init(&simulation_struct->state_mutex, NULL) != 0)
	{
		pthread_mutex_destroy(&simulation_struct->message);
		return (NULL);
	}
	simulation_struct->coders = coders_array;
	simulation_struct->dongles = dongles_array;
	simulation_struct->starting_time = starting_time;
	simulation_struct->stop_simulation = false;
	simulation_struct->compiles_required_completed = false;
	return (simulation_struct);
}
