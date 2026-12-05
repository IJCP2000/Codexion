/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation_utils.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ide-carv <ide-carv@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/05 19:24:19 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/05 20:09:58 by ide-carv         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

bool	thread_should_stop(t_simulation *datas_and_mutexes)
{
	bool	should_stop;

	should_stop = false;
	pthread_mutex_lock(&datas_and_mutexes->state_mutex);
	if ((datas_and_mutexes->stop_simulation == true)
		|| (datas_and_mutexes->compiles_required_completed == true))
	{
		should_stop = true;
	}
	pthread_mutex_unlock(&datas_and_mutexes->state_mutex);
	return (should_stop);
}

//3 = edf, 4 =fifo
long	priority_key(int scheduler, t_coder *coder,
				t_simulation *datas_and_mutexes)
{
	if (scheduler == 4)
		return (get_current_time());
	else if (scheduler == 3)
		return ((coder->last_compile_start) +(
				datas_and_mutexes->time_to_burnout));
	return (0);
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
		coder->last_compile_start = get_current_time();
	coder_status = coder->status;
	pthread_mutex_unlock(&datas_and_mutexes->state_mutex);
	return (coder_status);
}
