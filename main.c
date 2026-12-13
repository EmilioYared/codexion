/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: login <login@student.42beirut.com>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 12:00:00 by login             #+#    #+#             */
/*   Updated: 2026/12/02 12:00:00 by login            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	start_coders(t_sim *sim)
{
	int	i;

	sim->start = now_ms();
	i = 0;
	while (i < sim->n_coders)
	{
		sim->coders[i].last_compile = sim->start;
		i++;
	}
	i = 0;
	while (i < sim->n_coders)
	{
		if (pthread_create(&sim->coders[i].thread, NULL,
				coder_routine, &sim->coders[i]) != 0)
			break ;
		i++;
	}
	return (i);
}

static void	run_simulation(t_sim *sim)
{
	int	started;
	int	monitor_ok;
	int	i;

	started = start_coders(sim);
	monitor_ok = 0;
	if (started == sim->n_coders
		&& pthread_create(&sim->monitor, NULL, monitor_routine, sim) == 0)
		monitor_ok = 1;
	if (!monitor_ok)
		stop_simulation(sim);
	i = 0;
	while (i < started)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
	if (monitor_ok)
		pthread_join(sim->monitor, NULL);
}

int	main(int argc, char **argv)
{
	t_sim	sim;

	if (!parse_args(&sim, argc, argv))
	{
		fprintf(stderr, "Error: invalid arguments\n");
		fprintf(stderr, "Usage: ./codexion number_of_coders time_to_burnout "
			"time_to_compile time_to_debug time_to_refactor "
			"number_of_compiles_required dongle_cooldown fifo|edf\n");
		return (1);
	}
	if (!init_sim(&sim))
	{
		fprintf(stderr, "Error: malloc failed\n");
		return (1);
	}
	run_simulation(&sim);
	cleanup_sim(&sim);
	return (0);
}
