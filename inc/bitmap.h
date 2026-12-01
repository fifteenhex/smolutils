// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef _SMOLUTILS_BITMAP_H
#define _SMOLUTILS_BITMAP_H

#include "atomic.h"
#include "util.h"

#define BITMAP_WORD_BITS 32
#define BITMAP_WORDS(_bits) \
	(((_bits) + BITMAP_WORD_BITS - 1) / BITMAP_WORD_BITS)
#define DECLARE_BITMAP(_name, _bits) uint32_t _name[BITMAP_WORDS(_bits)]

static inline uint32_t *bitmap_word(uint32_t *map, unsigned int bit)
{
	return &map[bit / BITMAP_WORD_BITS];
}

static inline uint32_t bitmap_mask(unsigned int bit)
{
	return (uint32_t) 1 << (bit % BITMAP_WORD_BITS);
}

static inline void bitmap_zero(uint32_t *map, unsigned int bits)
{
	memset(map, 0, BITMAP_WORDS(bits) * sizeof(*map));
}

static inline void bitmap_fill(uint32_t *map, unsigned int bits)
{
	unsigned int full = bits / BITMAP_WORD_BITS;

	memset(map, 0xff, full * sizeof(*map));
	if (bits % BITMAP_WORD_BITS)
		map[full] = bitmap_mask(bits) - 1;
}

static inline bool bitmap_test(const uint32_t *map, unsigned int bit)
{
	return map[bit / BITMAP_WORD_BITS] & bitmap_mask(bit);
}

static inline void bitmap_set(uint32_t *map, unsigned int bit)
{
	*bitmap_word(map, bit) |= bitmap_mask(bit);
}

static inline void bitmap_clear(uint32_t *map, unsigned int bit)
{
	*bitmap_word(map, bit) &= ~bitmap_mask(bit);
}

static inline void bitmap_toggle(uint32_t *map, unsigned int bit)
{
	*bitmap_word(map, bit) ^= bitmap_mask(bit);
}

static inline bool bitmap_test_and_set(uint32_t *map, unsigned int bit)
{
	return atomic_fetch_or_u32(bitmap_word(map, bit), bitmap_mask(bit)) &
	       bitmap_mask(bit);
}

static inline bool bitmap_test_and_clear(uint32_t *map, unsigned int bit)
{
	return atomic_fetch_and_u32(bitmap_word(map, bit), ~bitmap_mask(bit)) &
	       bitmap_mask(bit);
}

static inline unsigned int __bitmap_find(const uint32_t *map, unsigned int bits,
					 unsigned int start, bool set)
{
	unsigned int bit = start;

	while (bit < bits) {
		uint32_t word = map[bit / BITMAP_WORD_BITS];

		if (!set)
			word = ~word;

		if (!(word >> (bit % BITMAP_WORD_BITS))) {
			bit = round_down(bit, BITMAP_WORD_BITS) +
			      BITMAP_WORD_BITS;
			continue;
		}

		if (word & bitmap_mask(bit))
			return bit;

		bit++;
	}

	return bits;
}

static inline unsigned int
bitmap_find_next_set(const uint32_t *map, unsigned int bits, unsigned int start)
{
	return __bitmap_find(map, bits, start, true);
}

static inline unsigned int bitmap_find_next_clear(const uint32_t *map,
						  unsigned int bits,
						  unsigned int start)
{
	return __bitmap_find(map, bits, start, false);
}

static inline unsigned int bitmap_find_first_set(const uint32_t *map,
						 unsigned int bits)
{
	return bitmap_find_next_set(map, bits, 0);
}

static inline unsigned int bitmap_find_first_clear(const uint32_t *map,
						   unsigned int bits)
{
	return bitmap_find_next_clear(map, bits, 0);
}

#define bitmap_for_each_set(_bit, _map, _bits)                              \
	for ((_bit) = bitmap_find_first_set(_map, _bits); (_bit) < (_bits); \
	     (_bit) = bitmap_find_next_set(_map, _bits, (_bit) + 1))

static inline unsigned int bitmap_weight(const uint32_t *map, unsigned int bits)
{
	unsigned int weight = 0;
	unsigned int bit;

	bitmap_for_each_set(bit, map, bits)
		weight++;

	return weight;
}

#endif /* _SMOLUTILS_BITMAP_H */
