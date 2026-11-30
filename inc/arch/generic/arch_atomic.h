// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef _SMOLUTILS_ARCH_GENERIC_ARCH_ATOMIC_H
#define _SMOLUTILS_ARCH_GENERIC_ARCH_ATOMIC_H

/* NOLINTNEXTLINE(readability-non-const-parameter), there is a store you just can't see it */
static inline uint32_t arch_cmpxchg_u32(uint32_t *p, uint32_t old, uint32_t new)
{
	__atomic_compare_exchange_n(p, &old, new, false, __ATOMIC_SEQ_CST,
				    __ATOMIC_SEQ_CST);

	return old;
}

/* NOLINTNEXTLINE(readability-non-const-parameter), there is a store you just can't see it */
static inline uint32_t arch_fetch_add_u32(uint32_t *p, uint32_t val)
{
	return __atomic_fetch_add(p, val, __ATOMIC_SEQ_CST);
}

/* NOLINTNEXTLINE(readability-non-const-parameter), there is a store you just can't see it */
static inline uint32_t arch_fetch_or_u32(uint32_t *p, uint32_t val)
{
	return __atomic_fetch_or(p, val, __ATOMIC_SEQ_CST);
}

/* NOLINTNEXTLINE(readability-non-const-parameter), there is a store you just can't see it */
static inline uint32_t arch_fetch_and_u32(uint32_t *p, uint32_t val)
{
	return __atomic_fetch_and(p, val, __ATOMIC_SEQ_CST);
}

#endif /* _SMOLUTILS_ARCH_GENERIC_ARCH_ATOMIC_H */
