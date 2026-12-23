/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   time.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eyared <eyared@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 15:02:39 by eyared            #+#    #+#             */
/*   Updated: 2026/12/03 10:14:21 by eyared           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	now_ms(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000L + tv.tv_usec / 1000);
}

long	sim_time(t_sim *sim)
{
	return (now_ms() - sim->start);
}

void	sleep_ms(t_sim *sim, long ms)
{
	long	end;

	end = now_ms() + ms;
	while (now_ms() < end && !is_stopped(sim))
		usleep(500);
}

void	timeout_in_ms(struct timespec *ts, long ms)
{
	struct timeval	tv;
	long			usec;

	gettimeofday(&tv, NULL);
	usec = tv.tv_usec + ms * 1000;
	ts->tv_sec = tv.tv_sec + usec / 1000000;
	ts->tv_nsec = (usec % 1000000) * 1000;
}
