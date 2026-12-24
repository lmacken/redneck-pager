// pager_blit.c - the game's picture -> the panel's image
//
// The game draws 480x222 in 256 colours. The panel takes 222x480 in RGB565,
// a quarter turn round: panel row y is game column y, read from the bottom
// up. Both backends go through here, so what the tests check is what the
// panel is sent.
//
// Copyright (C) 2026 Luke Macken
// GNU General Public License version 2 or later; see GPL.TXT.

#include "pager.h"

uint16_t pager_pal16[256];

void pager_setpalette(const unsigned char *rgbx, int stride)
{
	int i;

	for (i = 0; i < 256; i++, rgbx += stride)
		pager_pal16[i] = ((rgbx[0] & 0xf8) << 8) | ((rgbx[1] & 0xfc) << 3) | (rgbx[2] >> 3);
}

// A colour of the palette. On the Pager this is the DSP extension's indexed
// load (lhx), which the compiler does not choose for this table by itself: a
// pixel is a load, a shift, lhx and a store. lhx extends the sign, and only
// the low 16 bits are stored. (As in the Doom port's pager_blit.h.)
#ifdef __mips_dsp
#define PAL16(p, i) ((uint16_t)__builtin_mips_lhx((void *)(p), (int)(i) << 1))
#else
#define PAL16(p, i) ((p)[i])
#endif

// Eight game columns at a time. A column read top to bottom touches a new
// cache line for every pixel; eight neighbours share them, so this is one
// miss for eight pixels where a column by itself would have one for each.
#define STRIP 8

void pager_blit(const unsigned char *src, int pitch, uint16_t *panel)
{
	const uint16_t *pal = pager_pal16;
	int x, y, i;

	for (x = 0; x < PAGER_XDIM; x += STRIP) {
		const unsigned char *s = src + x + (PAGER_YDIM - 1) * pitch;
		uint16_t *d = panel + x * PANEL_W;

		for (y = 0; y < PAGER_YDIM; y++, s -= pitch, d++)
			for (i = 0; i < STRIP; i++)
				d[i * PANEL_W] = PAL16(pal, s[i]);
	}
}
