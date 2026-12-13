/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: login <login@student.42beirut.com>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 12:00:00 by login             #+#    #+#             */
/*   Updated: 2026/12/02 12:00:00 by login            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	has_burned_out(t_coder *coder)
{
	long	last;

	pthread_mutex_lock(&coder->mutex);
	last = coder->last_compile;
	pthread_mutex_unlock(&coder->mutex);
	return (now_ms() - last > coder->sim->t_burnout);
}

static int	all_compiled_enough(t_sim *sim)
{
	int	done;
	int	i;

	i = 0;
	while (i < sim->n_coders)
	{
		pthread_mutex_lock(&sim->coders[i].mutex);
		done = (sim->coders[i].compiles >= sim->compiles_required);
		pthread_mutex_unlock(&sim->coders[i].mutex);
		if (!done)
			return (0);
		i++;
	}
	return (1);
}

void	*monitor_routine(void *arg)
{
	t_sim	*sim;
	int		i;

	sim = (t_sim *)arg;
	while (!is_stopped(sim))
	{
		i = 0;
		while (i < sim->n_coders)
		{
			if (has_burned_out(&sim->coders[i]))
			{
				print_burnout(&sim->coders[i]);
				return (NULL);
			}
			i++;
		}
		if (all_compiled_enough(sim))
			stop_simulation(sim);
		usleep(1000);
	}
	return (NULL);
}
