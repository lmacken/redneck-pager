// "Build Engine & Tools" Copyright (c) 1993-1997 Ken Silverman
// Ken Silverman's official web site: "http://www.advsys.net/ken"
// See the included license file "BUILDLIC.TXT" for license info.
//
// direct.c - the panel's colours for a level that is drawn straight into its
// image (direct.h)
//
// This file has been added to Ken Silverman's original release
// in 2026 by Luke Macken, for the WiFi Pineapple Pager

#include <stdlib.h>
#include <string.h>

#include "build.h"
#include "engine_priv.h"
#include "direct.h"

int direct, xbytes = 1;
int direct_how = DRAW_LIGHT;
int direct_fine, direct_levels;
unsigned direct_now;
direct_rows *direct_pal[256];
uint16_t *direct_image;
const uint32_t *direct_hlinepal;

// ---- light -------------------------------------------------------------------------

// The game makes a colour darker by looking up, for each of 32 shades, which
// of the palette's other 255 colours is nearest to the right one. Often none
// is near, or one does for six shades and then comes a jump: the stripes along
// a wall. The panel has colours of its own. So a colour's way into the dark is
// taken from the game's table and smoothed, each shade with its neighbours,
// and there are two levels to a shade.
//
// (Not the colour times how bright the shade is, which is simpler: the table
// takes orange to red and grey to blue, and a room that is lit red in the game
// was orange.)

#define LEVELS 64
#define REACH 5                 // shades to either side

// The palette at each level, of 252 as the palette is. Made when first used.
static unsigned char lit[LEVELS][256][4];
static char lit_made[LEVELS];

static void light(int level)
{
	// between two shades: the levels are a quarter to either side of one, so
	// that together they are as bright as it was
	int at = max(2 * level - 1, 0), weight[32] = { 0 }, i, j, k, t, sum = 0;

	for (k = 0; k < 2; k++) {
		int s = min((at >> 2) + k, numpalookups - 1), part = k ? at & 3 : 4 - (at & 3);
		// the colour itself is only ever itself
		int reach = min(REACH, s), all = (reach + 1) * (reach + 1);

		for (j = -reach; j <= reach; j++)
			weight[min(s + j, numpalookups - 1)] += part * 4096 * (reach + 1 - abs(j)) / all;
	}
	for (t = 0; t < 32; t++)
		sum += weight[t];
	weight[min(at >> 2, numpalookups - 1)] += 16384 - sum;

	for (i = 0; i < 256; i++) {
		int r = 8192, g = 8192, b = 8192;

		for (t = max((at >> 2) - REACH, 0); t < numpalookups; t++) {
			const palette_t *p = &curpalette[palookup[0][(t << 8) + i]];
			if (!weight[t]) continue;
			r += weight[t] * p->r;
			g += weight[t] * p->g;
			b += weight[t] * p->b;
		}
		lit[level][i][0] = r >> 14;
		lit[level][i][1] = g >> 14;
		lit[level][i][2] = b >> 14;
	}
	lit_made[level] = 1;
}

// What is shown for 0 to 252 of red, green and blue, with the brightness of
// the menu and the tint of a hit or of slime, in the panel's bits. In two
// roundings: a quarter and three quarters of the way to the next of the
// panel's levels is where they go up.
static uint32_t shown_r[253], shown_g[253], shown_b[253];

static void ramp(uint32_t *to, int tint, int most, int shift)
{
	int part = palfadedelta >> 2, i;        // of 64
	const unsigned char *bright = usegammabrightness ? NULL : britable[curbrightness];

	for (i = 0; i < 253; i++) {
		int v = min(bright ? bright[i] : i, 252);

		v = (v * (64 - part) + tint * part) * most * 1024 / 252;
		to[i] = (uint32_t)((v + 0x4000) >> 16) << shift |
			(uint32_t)((v + 0xc000) >> 16) << (shift + 16);
	}
}

const uint32_t *direct_make(int pal, int level)
{
	const unsigned char *base;
	const uint32_t *from;
	direct_rows *all;
	uint32_t *row;
	int i;

	if (!palookup[pal]) pal = 0;
	base = palookup[pal];
	if (!(all = direct_pal[pal])) {
		all = direct_pal[pal] = (direct_rows *)calloc(1, sizeof(*all));
		if (!all) exit(1);
	}
	row = all->row[level];
	if (all->made[level] == direct_now)
		return row;
	all->made[level] = direct_now;

	if (!direct_fine) {
		for (i = 0; i < 256; i++)
			row[i] = pager_pal16[base[(level << 8) + i]] * 0x10001u;
	} else if (pal) {
		// other colours, from the same palette
		from = direct_shades(0, level << 7, 0);
		for (i = 0; i < 256; i++)
			row[i] = from[base[i]];
	} else {
		if (!lit_made[level]) light(level);
		for (i = 0; i < 256; i++) {
			const unsigned char *c = lit[level][i];
			row[i] = shown_r[c[0]] | shown_g[c[1]] | shown_b[c[2]];
		}
	}
	return row;
}

void direct_forget(void)
{
	direct_now++;
}

void direct_newpalette(void)
{
	static struct { palette_t pal[256], fade; int delta, bright, gamma; } was, is;

	if (!direct_levels) {
		direct_fine = direct_how == DRAW_LIGHT && numpalookups <= 32;
		direct_levels = min(numpalookups, LEVELS >> direct_fine) << direct_fine;
	}
	memcpy(is.pal, curpalette, sizeof(is.pal));
	is.fade = palfadergb;
	is.fade.f = 0;
	is.delta = palfadedelta;
	is.bright = curbrightness;
	is.gamma = usegammabrightness;
	if (direct_now && !memcmp(&was, &is, sizeof(was)))
		return;
	if (memcmp(was.pal, is.pal, sizeof(is.pal)))
		memset(lit_made, 0, sizeof(lit_made));
	was = is;
	ramp(shown_r, is.fade.r, 31, 11);
	ramp(shown_g, is.fade.g, 63, 5);
	ramp(shown_b, is.fade.b, 31, 0);
	direct_forget();
}

// ---- whole pictures ----------------------------------------------------------------

#define SPREAD(c) (((c) | (uint32_t)(c) << 16) & 0x07e0f81f)

// What setpalettefade() does to the palette, to a picture that has none.
void direct_fadeimage(uint16_t *to, const uint16_t *from, int r, int g, int b, int of64)
{
	unsigned part = (of64 + 1) >> 1, i;
	uint32_t c = SPREAD((r >> 1) << 11 | g << 5 | b >> 1) * part + 0x02008010;

	for (i = 0; i < PANEL_W * PANEL_H; i++) {
		uint32_t v = (SPREAD(from[i]) * (32 - part) + c) >> 5 & 0x07e0f81f;
		to[i] = v | v >> 16;
	}
}

// completemirror(): `rows` rows of the picture from p on, the `width` pixels
// right of p, go to `to` pixels right of p the other way round. Sixteen rows
// at a time: they are next to each other in the image.
void direct_mirror(void *at, int to, int width, int rows)
{
	static uint16_t part[PAGER_XDIM + 1][16];
	uint16_t *p = (uint16_t *)at;
	int k, n;

	for (; rows > 0; rows -= n, p -= n) {
		n = min(rows, 16);
		// (the last one is not drawn, and may not be there)
		for (k = 0; k < width - 1; k++)
			memcpy(part[k], p + (k + 1) * PANEL_W - (n - 1), n * 2);
		if (width > 1)
			memcpy(part[width - 1], part[width - 2], n * 2);
		for (k = 0; k < width; k++)
			memcpy(p + (to + k) * PANEL_W - (n - 1), part[width - 1 - k], n * 2);
	}
}
