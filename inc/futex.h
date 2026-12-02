// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef _SMOLUTILS_FUTEX_H
#define _SMOLUTILS_FUTEX_H

#include "atomic.h"

/*
 * Use futex_down()/futex_up() for a semaphore, wait for it
 * to change with futex_wait_while()/futex_set().
 * Don't mix.
 */

struct futex {
	uint32_t val;
	uint32_t waiters;
};

#define FUTEX_INIT(_val) {.val = (_val)}
#define DEFINE_FUTEX(_name, _val) struct futex _name = FUTEX_INIT(_val)

static inline void futex_init(struct futex *f, uint32_t val)
{
	atomic_store_u32(&f->waiters, 0);
	atomic_store_u32(&f->val, val);
}

static inline uint32_t futex_get(struct futex *f)
{
	return atomic_load_u32(&f->val);
}

/* check and maybe wait for f->val != val */
static inline int __futex_sleep(struct futex *f, uint32_t val,
				const struct timespec *deadline)
{
	long ret;

	atomic_fetch_add_u32(&f->waiters, 1);
	ret = futex(&f->val, FUTEX_WAIT_BITSET, val, deadline, NULL,
		    FUTEX_BITSET_MATCH_ANY);
	atomic_fetch_sub_u32(&f->waiters, 1);

	if (ret && errno == EAGAIN)
		return 0;

	return ret;
}

static inline void __futex_wake(struct futex *f, int nr)
{
	if (atomic_load_u32(&f->waiters))
		futex(&f->val, FUTEX_WAKE, nr, NULL, NULL, 0);
}

/* Wait until it isn't val, -1 on error with errno ETIMEDOUT or EINTR */
static inline int futex_wait_while(struct futex *f, uint32_t val,
				   const struct timespec *deadline)
{
	while (futex_get(f) == val) {
		if (__futex_sleep(f, val, deadline))
			return -1;
	}

	return 0;
}

/* Wakes everyone in futex_wait_while() */
static inline void futex_set(struct futex *f, uint32_t val)
{
	atomic_store_u32(&f->val, val);
	__futex_wake(f, INT_MAX);
}

static inline bool futex_trydown(struct futex *f)
{
	uint32_t val = futex_get(f);
	uint32_t was;

	while (val) {
		was = atomic_cmpxchg_u32(&f->val, val, val - 1);
		if (was == val)
			return true;
		val = was;
	}

	return false;
}

/* -1 on error with errno ETIMEDOUT or EINTR */
static inline int futex_down(struct futex *f, const struct timespec *deadline)
{
	while (!futex_trydown(f)) {
		if (__futex_sleep(f, 0, deadline))
			return -1;
	}

	return 0;
}

static inline void futex_up(struct futex *f)
{
	atomic_fetch_add_u32(&f->val, 1);
	__futex_wake(f, 1);
}

struct futex_event {
	uint32_t seq;
};

static inline uint32_t futex_event_get(const struct futex_event *ev)
{
	return atomic_load_u32(&ev->seq);
}

static inline void futex_event_signal(struct futex_event *ev)
{
	atomic_fetch_add_u32(&ev->seq, 1);
	futex(&ev->seq, FUTEX_WAKE, INT_MAX, NULL, NULL, 0);
}

/* Error is -1 with errno ETIMEDOUT or EINTR */
static inline int futex_event_wait(const struct futex_event *ev, uint32_t seen,
				   const struct timespec *deadline)
{
	while (futex_event_get(ev) == seen) {
		long ret = futex((uint32_t *) &ev->seq, FUTEX_WAIT_BITSET, seen,
				 deadline, NULL, FUTEX_BITSET_MATCH_ANY);

		if (ret && errno != EAGAIN)
			return -1;
	}

	return 0;
}

#endif /* _SMOLUTILS_FUTEX_H */
