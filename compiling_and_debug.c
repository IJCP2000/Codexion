/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   compiling_and_debug.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ide-carv <ide-carv@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 23:06:43 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/05 21:51:06 by ide-carv         ###   ########.fr       */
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

void	debug_release_dongles(t_coder *coder,
		t_dongle *first, t_dongle *second,
		int status)
{
	t_simulation	*datas_and_mutexes;

	datas_and_mutexes = coder->datas_and_mutexes;
	if (!thread_should_stop(datas_and_mutexes))
	{
		status = coder_status_update(coder, datas_and_mutexes);
		print_coder_status(datas_and_mutexes, coder, status);
	}
	release_dongle(first,
		datas_and_mutexes->dongle_cooldown);
	release_dongle(second,
		datas_and_mutexes->dongle_cooldown);
}

// if it returns false thread_should_stop was activated
// program should proceed to close
// 1 coder case, the 2 hands try to reach the same dongle
bool	compiling_and_debug(t_coder *coder, t_dongle *first,
							t_dongle *second, int status)
{
	t_simulation	*datas_and_mutexes;

	datas_and_mutexes = coder->datas_and_mutexes;
	if (!request_and_take_dongle(coder, first))
		return (false);
	if (second == first)
	{
		while (!thread_should_stop(datas_and_mutexes))
			usleep(1000);
		release_dongle(first, 0);
		return (false);
	}
	usleep(300);
	if (!request_and_take_dongle(coder, second))
	{
		release_dongle(first, 0);
		return (false);
	}
	debug_release_dongles(coder, first, second, status);
	print_and_sleep(coder, datas_and_mutexes, status);
	return (true);
}
