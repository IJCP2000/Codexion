/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ide-carv <ide-carv@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/05 16:45:50 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/05 17:32:34 by ide-carv         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
checks trough the usage of coders array
if any of them is burned out
and counts the coders that have already reached
number_of_compiles_required
*/
int	burned_check_comp_counter(t_simulation *simulation_data)
{
	int	i;
	int	finished_comp;

	i = 0;
	finished_comp = 0;
	while (i < simulation_data->number_of_coders)
	{
		if (get_current_time() - simulation_data->coders[i]->last_compile_start
			>= simulation_data->time_to_burnout)
		{
			simulation_data->stop_simulation = true;
			pthread_mutex_unlock(&simulation_data->state_mutex);
			pthread_mutex_lock(&simulation_data->message);
			printf("%ld %d burned out\n",
				get_current_time() - simulation_data->starting_time,
				simulation_data->coders[i]->id);
			pthread_mutex_unlock(&simulation_data->message);
			return (wake_all_coders(simulation_data), -1);
		}
		if (simulation_data->coders[i]->compilations_made
			>= simulation_data->number_of_compiles_required)
			finished_comp += 1;
		i++;
	}
	return (finished_comp);
}

// create a function Monitor to check if
// any coder is burned_out
// checks the full coders_array
void	*monitor(void *arg)
{
	t_simulation	*simulation_data;
	int				finished_comp;

	simulation_data = (t_simulation *)arg;
	finished_comp = 0;
	while (1)
	{
		pthread_mutex_lock(&simulation_data->state_mutex);
		finished_comp = burned_check_comp_counter(simulation_data);
		if (finished_comp == -1)
			return (NULL);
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

void	compile_debug_refractor(t_coder *coder,
							t_simulation *datas_and_mutexes,
							t_dongle *first, t_dongle *second)
{
	int	status;

	status = 0;
	while (!thread_should_stop(datas_and_mutexes))
	{
		if (!compiling_simulation(coder, first, second, status))
			return ;
		usleep(datas_and_mutexes->time_to_debug * 1000);
		if (thread_should_stop(datas_and_mutexes))
			return ;
		status = coder_status_update(coder, datas_and_mutexes);
		print_coder_status(datas_and_mutexes, coder, status);
		usleep(datas_and_mutexes->time_to_refactor * 1000);
	}
}

void	*simulation(void *arg)
{
	t_coder			*coder;
	t_simulation	*datas_and_mutexes;
	t_dongle		*first;
	t_dongle		*second;

	coder = (t_coder *)arg;
	datas_and_mutexes = coder->datas_and_mutexes;
	first = coder->left_hand;
	second = coder->right_hand;
	if (coder->id % 2 == 0)
	{
		first = coder->right_hand;
		second = coder->left_hand;
	}
	compile_debug_refractor(coder, datas_and_mutexes,
		first, second);
	return (NULL);
}
