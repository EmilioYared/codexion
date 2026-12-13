/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: login <login@student.42beirut.com>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 12:00:00 by login             #+#    #+#             */
/*   Updated: 2026/12/02 12:00:00 by login            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	is_valid_number(char *str)
{
	int	i;

	if (str[0] == '\0')
		return (0);
	i = 0;
	while (str[i])
	{
		if (str[i] < '0' || str[i] > '9')
			return (0);
		i++;
	}
	return (i <= 10);
}

static int	read_number(char *str, long *out)
{
	long	result;
	int		i;

	if (!is_valid_number(str))
		return (0);
	result = 0;
	i = 0;
	while (str[i])
	{
		result = result * 10 + (str[i] - '0');
		i++;
	}
	*out = result;
	return (result <= 2147483647);
}

static int	read_scheduler(t_sim *sim, char *str)
{
	if (strcmp(str, "fifo") == 0)
		sim->use_edf = 0;
	else if (strcmp(str, "edf") == 0)
		sim->use_edf = 1;
	else
		return (0);
	return (1);
}

int	parse_args(t_sim *sim, int argc, char **argv)
{
	long	values[7];
	int		i;

	if (argc != 9)
		return (0);
	i = 0;
	while (i < 7)
	{
		if (!read_number(argv[i + 1], &values[i]))
			return (0);
		i++;
	}
	if (values[0] < 1 || !read_scheduler(sim, argv[8]))
		return (0);
	sim->n_coders = values[0];
	sim->t_burnout = values[1];
	sim->t_compile = values[2];
	sim->t_debug = values[3];
	sim->t_refactor = values[4];
	sim->compiles_required = values[5];
	sim->cooldown = values[6];
	return (1);
}
