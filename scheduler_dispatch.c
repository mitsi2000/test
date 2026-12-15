/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_dispatch.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 00:14:15 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/15 00:53:14 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_deadline(t_sim *sim, t_coder *c)
{
	long	deadline;

	pthread_mutex_lock(&sim->state);
	deadline = c->last_compile + sim->cfg.time_to_burnout;
	pthread_mutex_unlock(&sim->state);
	return (deadline);
}

int	resources_available(t_coder *c, long now)
{
	t_dongle	*a;
	t_dongle	*b;
	int			available;

	a = c->first;
	b = c->second;
	pthread_mutex_lock(&a->mutex);
	if (a != b)
		pthread_mutex_lock(&b->mutex);
	available = (!a->taken && now >= a->available_at);
	if (a != b)
		available = (available && !b->taken && now >= b->available_at);
	if (a != b)
		pthread_mutex_unlock(&b->mutex);
	pthread_mutex_unlock(&a->mutex);
	return (available);
}

int	best_available_request(t_sim *sim, long now)
{
	int			i;
	int			best;
	t_request	*current;
	t_coder		*c;

	best = -1;
	i = 0;
	while (i < sim->scheduler_queue.size)
	{
		current = &sim->scheduler_queue.data[i];
		c = &sim->coders[current->coder_id - 1];
		if (resources_available(c, now)
			&& (best == -1 || heap_less(current,
					&sim->scheduler_queue.data[best])))
			best = i;
		i++;
	}
	return (best);
}

void	reserve_resources(t_coder *c)
{
	t_dongle	*a;
	t_dongle	*b;

	a = c->first;
	b = c->second;
	pthread_mutex_lock(&a->mutex);
	if (a != b)
		pthread_mutex_lock(&b->mutex);
	a->taken = 1;
	if (a != b)
		b->taken = 1;
	if (a != b)
		pthread_mutex_unlock(&b->mutex);
	pthread_mutex_unlock(&a->mutex);
}

void	dispatch_locked(t_sim *sim)
{
	int			index;
	t_request	req;
	t_coder		*c;

	while (sim->scheduler_queue.size > 0 && !is_stopped(sim))
	{
		index = best_available_request(sim, now_ms());
		if (index == -1)
			break ;
		req = sim->scheduler_queue.data[index];
		c = &sim->coders[req.coder_id - 1];
		reserve_resources(c);
		heap_remove_coder(&sim->scheduler_queue, req.coder_id);
		c->granted = 1;
		pthread_cond_broadcast(&sim->scheduler_cond);
	}
}
