/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eyared <eyared@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 10:03:18 by eyared            #+#    #+#             */
/*   Updated: 2026/12/04 12:46:02 by eyared           ###   ########.fr       */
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
