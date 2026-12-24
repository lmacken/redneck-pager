// "Build Engine & Tools" Copyright (c) 1993-1997 Ken Silverman
// Ken Silverman's official web site: "http://www.advsys.net/ken"
// See the included license file "BUILDLIC.TXT" for license info.
//
// direct.h - drawing a level straight into the panel's image
//
// The engine draws 256 colours into a screen of its own, which is then turned
// and converted for the panel (pager_blit.c). While `direct` is set it draws
// the panel's image instead: 16 bits a pixel, column x and row y of the
// picture at image[x*222 + 221-y]. Down a column of the picture is then
// backwards along a row of the image, so that a wall's pixels are next to
// each other, and one to the right is 222 pixels on.
//
// That is a level's view when it fills the screen, with everything drawn over
// it. Titles, the full map, a smaller view and pictures of the engine's that
// are drawn into a tile (cameras, a tilted view, the one kept with a saved
// game) go the old way, and the two can take turns from frame to frame. So
// does everything once there are voxels, which the game itself has none of.
//
// Where the engine leaves a hole, which now and then is a pixel or a few where
// walls meet, the old way shows the last picture through it. Here it is the one
// that this image had, from three pictures ago.
//
// This file has been added to Ken Silverman's original release
// in 2026 by Luke Macken, for the WiFi Pineapple Pager

#ifndef DIRECT_H
#define DIRECT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
#include "pager.h"

extern int direct;              // the picture being drawn is the panel's image
extern int xbytes;              // from a pixel to the one on its right
#define XAT(x) ((x) * xbytes)

enum { DRAW_SCREEN, DRAW_DIRECT, DRAW_LIGHT };
extern int direct_how;          // --draw, see pager_layer.c

// ---- frames (pager_layer.c) ----------------------------------------------------

void direct_begin(int same);    // same: start from the picture shown last
void direct_fade(int on);       // fadepal() is at work on the last picture

// ---- colours (direct.c) --------------------------------------------------------

// A row is the panel's colours for 256 entries of the palette at one light, in
// two roundings, 16 bits each: the drawers take the two in a chequerboard.
typedef uint32_t direct_row[256];
extern unsigned direct_now;     // which palette the rows have to be made for
typedef struct {
	unsigned made[64];          // the palette this row was made for
	direct_row row[64];
} direct_rows;
extern direct_rows *direct_pal[256];
extern int direct_fine;         // light levels for one of the game's: 1 << this
extern int direct_levels;

void direct_newpalette(void);   // look whether it has changed
void direct_forget(void);       // the rows are no longer right
const uint32_t *direct_make(int pal, int level);
void direct_fadeimage(uint16_t *to, const uint16_t *from, int r, int g, int b, int of64);
void direct_mirror(void *p, int to, int width, int rows);

// The row for a distance (8 bits below the point) and a shade.
static inline const uint32_t *direct_shades(int pal, int davis, int dashade)
{
	int level = (dashade << direct_fine) + (davis >> (8 - direct_fine));
	direct_rows *r = direct_pal[pal & 255];

	if (level < 0) level = 0;
	if (level >= direct_levels) level = direct_levels - 1;
	if (r && r->made[level] == direct_now) return r->row[level];
	return direct_make(pal & 255, level);
}

extern uint16_t *direct_image;
extern const uint32_t *direct_hlinepal; // what hlineasm4() draws with

// Which of the two roundings is first at p: (x + y) & 1. The compiler divides
// by a multiplication.
static inline int direct_odd(const uint16_t *p)
{
	unsigned at = p - direct_image;

	return (at / PANEL_W ^ at) & 1;
}

static inline void direct_pixel(intptr_t p, int col)
{
	*(uint16_t *)p = direct_shades(0, 0, 0)[col & 255] >> (direct_odd((uint16_t *)p) * 16);
}

#ifdef __cplusplus
}
#endif

#endif
