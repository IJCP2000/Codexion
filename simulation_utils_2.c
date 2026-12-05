/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation_utils_2.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ide-carv <ide-carv@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 23:06:43 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/05 17:35:21 by ide-carv         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"


void	release_dongle(t_dongle *dongle, long cooldown_duration)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->cooldown_timer = get_current_time() + cooldown_duration;
	dongle->is_available = true;
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}

// code->status(int): 1-> compiling, 2-> debugging, 3-> refracturing
int	coder_status_update(t_coder *coder, t_simulation *datas_and_mutexes)
{
	int	coder_status;

	coder_status = 0;
	pthread_mutex_lock(&datas_and_mutexes->state_mutex);
	if (coder->status + 1 == 4)
		coder->status = 1;
	else
		coder->status += 1;
	if (coder->status == 1)
	{
		coder->last_compile_start = get_current_time();
	}
	coder_status = coder->status;
	pthread_mutex_unlock(&datas_and_mutexes->state_mutex);
	return (coder_status);
}

// if it returns false thread_should_stop was activated
// program should proceed to close
// 1 coder case, the 2 hands try to reach the same dongle
bool	compiling_simulation(t_coder *coder, t_dongle *first,
							 t_dongle *second, int status)
{
	t_simulation	*datas_and_mutexes;

	datas_and_mutexes = coder->datas_and_mutexes;
	if (!request_and_take_dongle(coder, first))
		return (false);
	print_message_dongles(datas_and_mutexes, coder);
	if (second == first)
	{
		while(!thread_should_stop(coder->datas_and_mutexes))
			usleep(1000);
		release_dongle(first, 0);
		return (false);
	}
	usleep(500);
	if (!request_and_take_dongle(coder, second))
	{
		release_dongle(first, 0);
		return (false);
	}
	print_message_dongles(datas_and_mutexes, coder);
	status = coder_status_update(coder, datas_and_mutexes);
	print_coder_status(datas_and_mutexes, coder, status);
	usleep(datas_and_mutexes->time_to_compile * 1000);
	pthread_mutex_lock(&coder->datas_and_mutexes->state_mutex);
	coder->compilations_made += 1;
	pthread_mutex_unlock(&coder->datas_and_mutexes->state_mutex);
	if (!thread_should_stop(datas_and_mutexes))
	{
		status = coder_status_update(coder, datas_and_mutexes);
		print_coder_status(datas_and_mutexes, coder, status);
	}
	release_dongle(first,
		datas_and_mutexes->dongle_cooldown);
	release_dongle(second,
		datas_and_mutexes->dongle_cooldown);
	return (true);
}
