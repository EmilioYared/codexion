/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: login <login@student.42beirut.com>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 12:00:00 by login             #+#    #+#             */
/*   Updated: 2026/12/02 12:00:00 by login            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/time.h>
# include <unistd.h>

# define HEAP_CAPACITY 2

typedef struct s_request
{
	int		coder_id;
	long	deadline;
	long	request_time;
}	t_request;

typedef struct s_heap
{
	t_request	items[HEAP_CAPACITY];
	int			size;
	int			use_edf;
}	t_heap;

typedef struct s_dongle
{
	pthread_mutex_t	mutex;
	int				in_use;
	long			ready_at;
	t_heap			queue;
}	t_dongle;

typedef struct s_sim
{
	int				n_coders;
	long			t_burnout;
	long			t_compile;
	long			t_debug;
	long			t_refactor;
	long			compiles_required;
	long			cooldown;
	int				use_edf;
	long			start;
	int				stopped;
	pthread_mutex_t	stop_mutex;
	pthread_mutex_t	print_mutex;
	pthread_mutex_t	table_mutex;
	pthread_cond_t	table_cond;
	pthread_t		monitor;
	struct s_coder	*coders;
	t_dongle		*dongles;
}	t_sim;

typedef struct s_coder
{
	int				id;
	pthread_t		thread;
	t_dongle		*left;
	t_dongle		*right;
	long			last_compile;
	long			compiles;
	pthread_mutex_t	mutex;
	t_sim			*sim;
}	t_coder;

int		parse_args(t_sim *sim, int argc, char **argv);

int		init_sim(t_sim *sim);
void	cleanup_sim(t_sim *sim);

long	now_ms(void);
long	sim_time(t_sim *sim);
void	sleep_ms(t_sim *sim, long ms);
void	timeout_in_ms(struct timespec *ts, long ms);

int		is_stopped(t_sim *sim);
void	stop_simulation(t_sim *sim);
void	print_status(t_coder *coder, char *msg);
void	print_burnout(t_coder *coder);

void	heap_push(t_heap *heap, t_request req);
void	heap_remove(t_heap *heap, int coder_id);

int		take_dongles(t_coder *coder, t_request req);

void	*coder_routine(void *arg);
void	*monitor_routine(void *arg);

#endif
