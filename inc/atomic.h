// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef _SMOLUTILS_ATOMIC_H
#define _SMOLUTILS_ATOMIC_H

/* Potentially arch specific nightmares */
#include "arch_atomic.h"

static inline uint32_t atomic_load_u32(const uint32_t *p)
{
	return __atomic_load_n(p, __ATOMIC_SEQ_CST);
}

/* NOLINTNEXTLINE(readability-non-const-parameter), there is a store you just can't see it */
static inline void atomic_store_u32(uint32_t *p, uint32_t val)
{
	__atomic_store_n(p, val, __ATOMIC_SEQ_CST);
}

/* If *p is old set it to new then return what *p was */
static inline uint32_t atomic_cmpxchg_u32(uint32_t *p, uint32_t old,
					  uint32_t new)
{
	return arch_cmpxchg_u32(p, old, new);
}

static inline uint32_t atomic_fetch_add_u32(uint32_t *p, uint32_t val)
{
	return arch_fetch_add_u32(p, val);
}

static inline uint32_t atomic_fetch_sub_u32(uint32_t *p, uint32_t val)
{
	return atomic_fetch_add_u32(p, -val);
}

static inline uint32_t atomic_fetch_or_u32(uint32_t *p, uint32_t val)
{
	return arch_fetch_or_u32(p, val);
}

static inline uint32_t atomic_fetch_and_u32(uint32_t *p, uint32_t val)
{
	return arch_fetch_and_u32(p, val);
}

#endif /* _SMOLUTILS_ATOMIC_H */
