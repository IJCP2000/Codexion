/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   priority_queue.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ide-carv <ide-carv@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 22:37:21 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/04 22:37:21 by ide-carv         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */
#include "codexion.h"

// function which creates and alocates the priority queue/array
// it's only called once during initial setup for each dongle
t_priority	*init_priority_queue(int number_of_coders)
{
	t_priority	*queue;

	queue = malloc(sizeof(t_priority));
	if (!queue)
		return (NULL);
	queue->coders_priority_queue = malloc(sizeof(t_request) * number_of_coders);
	if (!queue->coders_priority_queue)
	{
		free (queue);
		return (NULL);
	}
	queue->capacity = number_of_coders;
	queue->size = 0;
	return (queue);
}

// helper functio to swap coders priority position in priority array
// why a pointer you may ask ? well it needs to contain
// the variables of the struct, so we4 may compare
// priority keys and know to which code it coresponds to
void	swap_coders(t_request *a, t_request *b)
{
	t_request	temp;

	temp = *a;
	*a = *b;
	*b = temp;
}

/*
If both have diferent keys,
if b_coder > a_coder = false -> will swap positions;
If both have same key, the 1st coder to be "made" has priority;
*/
static bool	is_highter_priority(t_request a, t_request b)
{
	if (a.priority_key != b.priority_key)
		return (a.priority_key > b.priority_key);
	return (a.coder_id < b.coder_id);
}

// adds the coder reuqesting the dongle struct to
// the min-heap priority queue
// It's called every time a coder thread requests acess
// to dongles
void	add_request(t_priority *queue, int id, long coder_priority_key)
{
	int	current_idx;
	int	parent_idx;

	if (!queue || queue->size >= queue->capacity)
	{
		printf("OI! Either queue was not init or is full.");
		return ;
	}
	current_idx = queue->size;
	queue->coders_priority_queue[current_idx].coder_id = id;
	queue->coders_priority_queue[current_idx].priority_key = coder_priority_key;
	queue->size++;
	while (current_idx > 0)
	{
		parent_idx = (current_idx - 1) / 2;
		if (is_highter_priority(queue->coders_priority_queue[current_idx],
				queue->coders_priority_queue[parent_idx]))
		{
			swap_coders(&queue->coders_priority_queue[current_idx],
				&queue->coders_priority_queue[parent_idx]);
			current_idx = parent_idx;
		}
		else
			break ;
	}
}

void	pop_request(t_priority *queue)
{
	int			i;
	int			coder;
	t_request	*coders_priority_queue;

	coders_priority_queue = queue->coders_priority_queue;
	if (!queue || queue->size <= 0)
		return ;
	(coders_priority_queue[0] = coders_priority_queue[--queue->size]);
	i = 0;
	while ((2 * i + 1) < queue->size)
	{
		coder = 2 * i + 1;
		if (coder + 1 < queue->size
			&& is_highter_priority(coders_priority_queue[coder + 1],
				coders_priority_queue[coder]))
			coder++;
		if (is_highter_priority(coders_priority_queue[i],
				coders_priority_queue[coder]))
			break ;
		swap_coders(&coders_priority_queue[i],
			&coders_priority_queue[coder]);
		i = coder;
	}
}
