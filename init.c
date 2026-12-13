/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: login <login@student.42beirut.com>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 12:00:00 by login             #+#    #+#             */
/*   Updated: 2026/12/02 12:00:00 by login            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	init_dongles(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->n_coders)
	{
		memset(&sim->dongles[i], 0, sizeof(t_dongle));
		sim->dongles[i].queue.use_edf = sim->use_edf;
		pthread_mutex_init(&sim->dongles[i].mutex, NULL);
		i++;
	}
}

static void	init_coders(t_sim *sim)
{
	t_coder	*coder;
	int		i;

	i = 0;
	while (i < sim->n_coders)
	{
		coder = &sim->coders[i];
		memset(coder, 0, sizeof(t_coder));
		coder->id = i + 1;
		coder->sim = sim;
		coder->left = &sim->dongles[i];
		coder->right = &sim->dongles[(i + 1) % sim->n_coders];
		pthread_mutex_init(&coder->mutex, NULL);
		i++;
	}
}

int	init_sim(t_sim *sim)
{
	sim->coders = malloc(sizeof(t_coder) * sim->n_coders);
	sim->dongles = malloc(sizeof(t_dongle) * sim->n_coders);
	if (!sim->coders || !sim->dongles)
	{
		free(sim->coders);
		free(sim->dongles);
		return (0);
	}
	sim->stopped = 0;
	pthread_mutex_init(&sim->stop_mutex, NULL);
	pthread_mutex_init(&sim->print_mutex, NULL);
	pthread_mutex_init(&sim->table_mutex, NULL);
	pthread_cond_init(&sim->table_cond, NULL);
	init_dongles(sim);
	init_coders(sim);
	return (1);
}

void	cleanup_sim(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->n_coders)
	{
		pthread_mutex_destroy(&sim->dongles[i].mutex);
		pthread_mutex_destroy(&sim->coders[i].mutex);
		i++;
	}
	pthread_mutex_destroy(&sim->stop_mutex);
	pthread_mutex_destroy(&sim->print_mutex);
	pthread_mutex_destroy(&sim->table_mutex);
	pthread_cond_destroy(&sim->table_cond);
	free(sim->coders);
	free(sim->dongles);
}
