/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: login <login@student.42beirut.com>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 12:00:00 by login             #+#    #+#             */
/*   Updated: 2026/12/02 12:00:00 by login            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static t_request	make_request(t_coder *coder)
{
	t_request	req;

	pthread_mutex_lock(&coder->mutex);
	req.coder_id = coder->id;
	req.deadline = coder->last_compile + coder->sim->t_burnout;
	pthread_mutex_unlock(&coder->mutex);
	req.request_time = now_ms();
	return (req);
}

static void	release_dongles(t_coder *coder)
{
	t_sim	*sim;
	long	ready_at;

	sim = coder->sim;
	pthread_mutex_lock(&sim->table_mutex);
	ready_at = now_ms() + sim->cooldown;
	pthread_mutex_lock(&coder->left->mutex);
	coder->left->in_use = 0;
	coder->left->ready_at = ready_at;
	pthread_mutex_unlock(&coder->left->mutex);
	pthread_mutex_lock(&coder->right->mutex);
	coder->right->in_use = 0;
	coder->right->ready_at = ready_at;
	pthread_mutex_unlock(&coder->right->mutex);
	pthread_cond_broadcast(&sim->table_cond);
	pthread_mutex_unlock(&sim->table_mutex);
}

static void	compile(t_coder *coder)
{
	print_status(coder, "has taken a dongle");
	print_status(coder, "has taken a dongle");
	pthread_mutex_lock(&coder->mutex);
	coder->last_compile = now_ms();
	pthread_mutex_unlock(&coder->mutex);
	print_status(coder, "is compiling");
	sleep_ms(coder->sim, coder->sim->t_compile);
	pthread_mutex_lock(&coder->mutex);
	coder->compiles++;
	pthread_mutex_unlock(&coder->mutex);
	release_dongles(coder);
}

static void	work_alone(t_coder *coder)
{
	print_status(coder, "has taken a dongle");
	while (!is_stopped(coder->sim))
		usleep(500);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;

	coder = (t_coder *)arg;
	if (coder->left == coder->right)
	{
		work_alone(coder);
		return (NULL);
	}
	while (!is_stopped(coder->sim))
	{
		if (!take_dongles(coder, make_request(coder)))
			break ;
		compile(coder);
		print_status(coder, "is debugging");
		sleep_ms(coder->sim, coder->sim->t_debug);
		print_status(coder, "is refactoring");
		sleep_ms(coder->sim, coder->sim->t_refactor);
	}
	return (NULL);
}
