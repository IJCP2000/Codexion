/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   arguments_checkers.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ide-carv <ide-carv@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 21:55:21 by ide-carv          #+#    #+#             */
/*   Updated: 2026/12/04 21:55:21 by ide-carv         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */
#include "codexion.h"

// filling of the init arguments struct
// this is done bc a thread can only
// accept one single pointer argmt
// 3 = edf, 4 = fifo
t_simulation	*arguments_structure_filling(long *long_arguments,
											int scheduler)
{
	t_simulation	*variables;

	variables = malloc(sizeof(t_simulation));
	if (!variables)
		return (NULL);
	if (scheduler != 3 && scheduler != 4)
	{
		printf("Error: Invalid Scheduler given as argument.");
		return (NULL);
	}
	if (long_arguments == NULL)
		return (NULL);
	variables->number_of_coders = long_arguments[0];
	variables->time_to_burnout = long_arguments[1];
	variables->time_to_compile = long_arguments[2];
	variables->time_to_debug = long_arguments[3];
	variables->time_to_refactor = long_arguments[4];
	variables->number_of_compiles_required = long_arguments[5];
	variables->dongle_cooldown = long_arguments[6];
	variables->scheduler = scheduler;
	return (variables);
}

static bool	is_valid_arg(char *str, int idx)
{
	long	res;
	int		i;

	res = 0;
	i = 0;
	if (!str || !str[0])
		return (false);
	while (str[i])
	{
		if (str[i] == ' ' || (str[i] >= '\t' && str[i] <= '\r'))
			i++;
		if (str[i] < '0' || str[i] > '9')
			return (false);
		res = res * 10 + (str[i] - '0');
		if (res > INT_MAX)
			return (false);
		i++;
	}
	if ((idx == 0 || idx == 1 || idx == 5) && res <= 0)
		return (false);
	return (true);
}

// int args checker of validation
long	*validation_long_args(char **argv)
{
	int		i;
	long	*long_arguments;

	i = 0;
	long_arguments = malloc(sizeof(long) * 7);
	if (!long_arguments)
		return (NULL);
	while (i < 7)
	{
		if (!is_valid_arg(argv[i + 1], i))
		{
			free(long_arguments);
			printf("An invalid long argument was given\n");
			return (NULL);
		}
		long_arguments[i] = atoi(argv[i + 1]);
		i++;
	}
	return (long_arguments);
}

// scheduler validator
int	valid_scheduler(char *scheduler)
{
	if (strcmp(scheduler, "fifo") == 0)
		return (4);
	if (strcmp(scheduler, "edf") == 0)
		return (3);
	return (0);
}

// helper function for arguments chekers
// main input arguments checker function
t_simulation	*struct_and_check(int argc, char **argv)
{
	int				scheduler;
	long			*long_args;
	t_simulation	*args;

	scheduler = 0;
	if (argc != 9)
	{
		printf("Error: Not enought arguments to initialize program.");
		return (NULL);
	}
	long_args = validation_long_args(argv);
	scheduler = valid_scheduler(argv[8]);
	if (long_args == NULL || scheduler == 0)
	{
		printf("Error: Invalid argument given during input.\n");
		free(long_args);
		return (NULL);
	}
	args = arguments_structure_filling(long_args, scheduler);
	free(long_args);
	return (args);
}
