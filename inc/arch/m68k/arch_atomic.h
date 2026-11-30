// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef _SMOLUTILS_ARCH_M68K_ARCH_ATOMIC_H
#define _SMOLUTILS_ARCH_M68K_ARCH_ATOMIC_H

#ifdef __GCC_HAVE_SYNC_COMPARE_AND_SWAP_4
#include "../generic/arch_atomic.h"
#else
/*
 * 68000 (and some others) have no CAS instruction and use the kernel's syscall.
 * __atomic_compare_exchange_n() turns into __sync_val_compare_and_swap_4() and
 * somehow get to the syscall and I don't want to wire that stuff up so we just
 * call it here.
 */
static inline uint32_t arch_cmpxchg_u32(uint32_t *p, uint32_t old, uint32_t new)
{
	return atomic_cmpxchg_32(p, old, new);
}

/* Don't look too hard, we only have one CPU, it'll be fine!! */
#define CMPXCHG_LOOP(_p, _old, _new)                                       \
	do {                                                               \
		uint32_t __was;                                            \
                                                                           \
		while ((__was = arch_cmpxchg_u32(_p, _old, _new)) != _old) \
			_old = __was;                                      \
	} while (0)

static inline uint32_t arch_fetch_add_u32(uint32_t *p, uint32_t val)
{
	uint32_t old = *p;

	CMPXCHG_LOOP(p, old, old + val);

	return old;
}

static inline uint32_t arch_fetch_or_u32(uint32_t *p, uint32_t val)
{
	uint32_t old = *p;

	CMPXCHG_LOOP(p, old, old | val);

	return old;
}

static inline uint32_t arch_fetch_and_u32(uint32_t *p, uint32_t val)
{
	uint32_t old = *p;

	CMPXCHG_LOOP(p, old, old & val);

	return old;
}
#endif

#endif /* _SMOLUTILS_ARCH_M68K_ARCH_ATOMIC_H */
