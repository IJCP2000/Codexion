/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+
	+:+     */
/*   By: ide-carv <ide-carv@student.42porto.com>    +#+  +:+
	+#+        */
/*                                                +#+#+#+#+#+
	+#+           */
/*   Created: 2026/12/04 18:52:52 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/04 18:52:52 by ide-carv         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */
#include "codexion.h"

// allocate memory for dongles_array
t_dongle	**dongles_array_malloc(t_simulation *simulation_data)
{
	t_dongle	**dongles_array;

	dongles_array = malloc(sizeof(t_dongle *)
			* simulation_data->number_of_coders);
	if (!dongles_array)
	{
		free(simulation_data);
		return (NULL);
	}
	return (dongles_array);
}

// allocate memory for coders_array
t_coder	**coders_array_malloc(t_simulation *simulation_data)
{
	t_coder	**coders_array;

	coders_array = malloc(sizeof(t_coder *)
			* simulation_data->number_of_coders);
	if (!coders_array)
	{
		free(simulation_data);
		return (NULL);
	}
	return (coders_array);
}

void	init_coders_queue_dongles(t_simulation *simulation_data,
	t_dongle **dongles_array, t_coder **coders_array,
	t_priority *priority_queue)
{
	int	i;

	dongles_array = dongles_array_malloc(simulation_data);
	coders_array = coders_array_malloc(simulation_data);
	i = 0;
	while (i < simulation_data->number_of_coders)
	{
		priority_queue = init_priority_queue(simulation_data->number_of_coders);
		dongles_array[i] = init_dongle_struct(priority_queue);
		coders_array[i] = init_coder_struct(i);
		i++;
	}
	i = 0;
	while (i < simulation_data->number_of_coders)
	{
		coders_array[i]->left_hand = dongles_array[i];
		coders_array[i]->right_hand = dongles_array[(i + 1)
			% simulation_data->number_of_coders];
		coders_array[i]->last_compile_start = get_current_time();
		i++;
	}
	simulation_data = init_simulation(simulation_data,
			coders_array, dongles_array,
			get_current_time());
}

void	init_sim_threads(t_simulation *simulation_data,
	pthread_t thread_monitor)
{
	int			i;
	t_coder		**coders_array;
	t_dongle	**dongles_array;

	i = 0;
	coders_array = simulation_data->coders;
	dongles_array = simulation_data->dongles;
	while (i < simulation_data->number_of_coders)
	{
		coders_array[i]->datas_and_mutexes = simulation_data;
		pthread_create(&coders_array[i]->thread_id, NULL, simulation,
			coders_array[i]);
		i++;
	}
	pthread_create(&thread_monitor, NULL, monitor, simulation_data);
	pthread_join(thread_monitor, NULL);
	i = 0;
	while (i < simulation_data->number_of_coders)
	{
		pthread_join(coders_array[i]->thread_id, NULL);
		i++;
	}
	free_all(simulation_data, dongles_array, coders_array);
}

int	main(int argc, char **argv)
{
	t_priority		*priority_queue;
	t_dongle		**dongles_array;
	t_coder			**coders_array;
	t_simulation	*simulation_data;
	pthread_t		thread_monitor;

	dongles_array = NULL;
	coders_array = NULL;
	priority_queue = NULL;
	thread_monitor = 0;
	simulation_data = struct_and_check(argc, argv);
	if (!simulation_data)
		return (1);
	init_coders_queue_dongles(simulation_data, dongles_array,
		coders_array, priority_queue);
	init_sim_threads(simulation_data, thread_monitor);
	return (0);
}
