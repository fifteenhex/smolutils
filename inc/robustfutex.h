// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef _SMOLUTILS_ROBUSTFUTEX_H
#define _SMOLUTILS_ROBUSTFUTEX_H

#include "atomic.h"

struct robust_futex {
	struct robust_list node;
	uint32_t word;
};

static struct robust_list_head __robust_head __attribute__((unused));
static pid_t __robust_tid __attribute__((unused));

static inline void __robust_add(struct robust_futex *rf)
{
	struct robust_list_head *head = &__robust_head;

	if (__robust_tid != gettid()) {
		head->list.next = &head->list;
		head->futex_offset = offsetof(struct robust_futex, word);
		head->list_op_pending = NULL;
		set_robust_list(head, sizeof(*head));
		__robust_tid = gettid();
	}

	rf->node.next = head->list.next;
	head->list.next = &rf->node;
}

static inline void __robust_del(struct robust_futex *rf)
{
	struct robust_list *prev = &__robust_head.list;

	while (prev->next && prev->next != &__robust_head.list) {
		if (prev->next == &rf->node) {
			prev->next = rf->node.next;
			return;
		}
		prev = prev->next;
	}
}

static inline void robust_futex_own(struct robust_futex *rf)
{
	atomic_store_u32(&rf->word, gettid() | FUTEX_WAITERS);
	__robust_add(rf);
}

static inline void robust_futex_release(struct robust_futex *rf)
{
	__robust_del(rf);
	atomic_store_u32(&rf->word, FUTEX_OWNER_DIED);
	futex(&rf->word, FUTEX_WAKE, INT_MAX, NULL, NULL, 0);
}

static inline bool robust_futex_dead(const struct robust_futex *rf)
{
	return atomic_load_u32(&rf->word) & FUTEX_OWNER_DIED;
}

#endif /* _SMOLUTILS_ROBUSTFUTEX_H */
