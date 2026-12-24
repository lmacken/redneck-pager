// "Build Engine & Tools" Copyright (c) 1993-1997 Ken Silverman
// Ken Silverman's official web site: "http://www.advsys.net/ken"
// See the included license file "BUILDLIC.TXT" for license info.
//
// direct_draw.h - the loops of a-c.c, drawing into the panel's image
//
// For a-c.c, which hands over to these while `direct` is set (direct.h). They
// are its loops; what differs is that a pixel is 16 bits, that the one below
// is the one before and the one on the right 222 further on, and that two are
// drawn a turn, each in its own rounding of the colour.
//
// This file has been added to Ken Silverman's original release
// in 2026 by Luke Macken, for the WiFi Pineapple Pager

#include "direct.h"

// How a pixel goes on what is there. (THIN and THICK: a third and two thirds
// of the new colour, which is what the game's table of mixed colours does.)
enum { SOLID, MASKED, THICK, THIN };

#define DOWN (-1)
#define UP 1
#define RIGHT PANEL_W
#define LEFT (-PANEL_W)

// (An indexed load of the DSP extension, as in pager_blit.c.)
#ifdef __mips_dsp
#define COLOUR(row, c) ((uint16_t)__builtin_mips_lhx((void *)(row), (int)(c) << 2))
#else
#define COLOUR(row, c) (*(const uint16_t *)((row) + (c) * 4))
#endif

static inline __attribute__((always_inline))
void put(uint16_t *p, const char *row, unsigned c, const int how)
{
	uint32_t was, is;

	if (how == SOLID) {
		*p = COLOUR(row, c);
	} else if (c != 255) {
		if (how == MASKED) {
			*p = COLOUR(row, c);
			return;
		}
		was = *p;
		is = COLOUR(row, c);
		was = (was | was << 16) & 0x07e0f81f;
		is = (is | is << 16) & 0x07e0f81f;
		is = (is * (how == THICK ? 21 : 11) + was * (how == THICK ? 11 : 21) + 0x02008010)
			>> 5 & 0x07e0f81f;
		*p = is | is >> 16;
	}
}

// The two roundings, the one for the pixel at p first. (Little-endian: the low
// half of an entry is in front.)
#define ROWS(row) \
	const char *row0 = (const char *)(row) + direct_odd(p) * 2; \
	const char *row1 = (const char *)((intptr_t)row0 ^ 2)

// next: the texture's next pixel, a statement expression
#define RUN(n, step, how, next) \
	do { \
		for (; (n) > 1; (n) -= 2, p += 2 * (step)) { \
			put(p, row0, next, how); \
			put(p + (step), row1, next, how); \
		} \
		if ((n) > 0) put(p, row0, next, how); \
	} while (0)

static inline __attribute__((always_inline))
void direct_vline(uint16_t *p, int n, const void *row, const unsigned char *buf,
	unsigned v, int vinc, int logy, const int how)
{
	ROWS(row);

	RUN(n, DOWN, how, ({ unsigned c = buf[v >> logy]; v += vinc; c; }));
}

static inline __attribute__((always_inline))
void direct_hline(uint16_t *p, int n, const int step, const void *row, const unsigned char *buf,
	unsigned bx, int xinc, unsigned by, int yinc, int logx, int logy, const int how)
{
	const int shx = 32 - logx, shy = 32 - logy;
	ROWS(row);

	RUN(n, step, how, ({
		unsigned c = buf[((bx >> shx) << logy) + (by >> shy)];
		bx += xinc; by += yinc; c; }));
}

static inline __attribute__((always_inline))
void direct_sprite(uint16_t *p, int n, const void *row, const unsigned char *buf,
	int bx, int xinc, int by, int yinc, int ysiz, const int how)
{
	ROWS(row);

	RUN(n, DOWN, how, ({
		unsigned c = buf[(bx >> 16) * ysiz + (by >> 16)];
		bx += xinc; by += yinc; c; }));
}
