/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: login <login@student.42beirut.com>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 12:00:00 by login             #+#    #+#             */
/*   Updated: 2026/12/02 12:00:00 by login            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	is_free(t_dongle *dongle, long now)
{
	int	result;

	pthread_mutex_lock(&dongle->mutex);
	result = (!dongle->in_use && now >= dongle->ready_at);
	pthread_mutex_unlock(&dongle->mutex);
	return (result);
}

static int	may_use(t_coder *coder, t_dongle *dongle, long now)
{
	t_request	top;
	t_coder		*rival;
	t_sim		*sim;

	sim = coder->sim;
	pthread_mutex_lock(&dongle->mutex);
	top = dongle->queue.items[0];
	pthread_mutex_unlock(&dongle->mutex);
	if (top.coder_id == coder->id)
		return (1);
	rival = &sim->coders[top.coder_id - 1];
	if (is_free(rival->left, now) && is_free(rival->right, now))
		return (0);
	return (top.deadline > now + sim->t_compile + sim->cooldown);
}

static void	grab(t_coder *coder, t_dongle *dongle)
{
	pthread_mutex_lock(&dongle->mutex);
	heap_remove(&dongle->queue, coder->id);
	dongle->in_use = 1;
	pthread_mutex_unlock(&dongle->mutex);
}

static int	try_start(t_coder *coder)
{
	long	now;

	now = now_ms();
	if (!is_free(coder->left, now) || !is_free(coder->right, now))
		return (0);
	if (!may_use(coder, coder->left, now)
		|| !may_use(coder, coder->right, now))
		return (0);
	grab(coder, coder->left);
	grab(coder, coder->right);
	return (1);
}

int	take_dongles(t_coder *coder, t_request req)
{
	struct timespec	timeout;
	t_sim			*sim;
	int				started;

	sim = coder->sim;
	pthread_mutex_lock(&sim->table_mutex);
	pthread_mutex_lock(&coder->left->mutex);
	heap_push(&coder->left->queue, req);
	pthread_mutex_unlock(&coder->left->mutex);
	pthread_mutex_lock(&coder->right->mutex);
	heap_push(&coder->right->queue, req);
	pthread_mutex_unlock(&coder->right->mutex);
	started = try_start(coder);
	while (!started && !is_stopped(sim))
	{
		timeout_in_ms(&timeout, 1);
		pthread_cond_timedwait(&sim->table_cond, &sim->table_mutex, &timeout);
		started = try_start(coder);
	}
	pthread_mutex_unlock(&sim->table_mutex);
	return (started);
}
