/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: login <login@student.42beirut.com>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 12:00:00 by login             #+#    #+#             */
/*   Updated: 2026/12/02 12:00:00 by login            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	comes_first(t_heap *heap, t_request a, t_request b)
{
	if (heap->use_edf && a.deadline != b.deadline)
		return (a.deadline < b.deadline);
	if (a.request_time != b.request_time)
		return (a.request_time < b.request_time);
	return (a.coder_id < b.coder_id);
}

static void	sift_up(t_heap *heap, int i)
{
	t_request	tmp;
	int			parent;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!comes_first(heap, heap->items[i], heap->items[parent]))
			return ;
		tmp = heap->items[i];
		heap->items[i] = heap->items[parent];
		heap->items[parent] = tmp;
		i = parent;
	}
}

static void	sift_down(t_heap *heap, int i)
{
	t_request	tmp;
	int			best;
	int			child;

	while (1)
	{
		best = i;
		child = 2 * i + 1;
		if (child < heap->size
			&& comes_first(heap, heap->items[child], heap->items[best]))
			best = child;
		child = 2 * i + 2;
		if (child < heap->size
			&& comes_first(heap, heap->items[child], heap->items[best]))
			best = child;
		if (best == i)
			return ;
		tmp = heap->items[i];
		heap->items[i] = heap->items[best];
		heap->items[best] = tmp;
		i = best;
	}
}

void	heap_push(t_heap *heap, t_request req)
{
	if (heap->size >= HEAP_CAPACITY)
		return ;
	heap->items[heap->size] = req;
	heap->size++;
	sift_up(heap, heap->size - 1);
}

void	heap_remove(t_heap *heap, int coder_id)
{
	int	i;

	i = 0;
	while (i < heap->size && heap->items[i].coder_id != coder_id)
		i++;
	if (i == heap->size)
		return ;
	heap->size--;
	heap->items[i] = heap->items[heap->size];
	if (i < heap->size)
	{
		sift_down(heap, i);
		sift_up(heap, i);
	}
}
