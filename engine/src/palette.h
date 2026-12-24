#ifndef PALETTE_H
#define PALETTE_H

// EDuke32 compatibility

//#include "common_game.h"
#include "compat.h"
/* frank-redneck: Rednukem counts its base palettes in an enum (common_game.h:
 * BASEPALCOUNT, 8) and loads a movie's into one more: the table has 16 */
#define FRANK_BASEPALS 16
//#define BASEPAL 0

void paletteSetColorTable(int32_t id, const uint8_t *table);
void videoSetPalette(char dabrightness, uint8_t dapalid, uint8_t flags);
int32_t videoUpdatePalette(int32_t start, int32_t num);
int32_t paletteSetLookupTable(int32_t palnum, const uint8_t *shtab);

extern uint8_t basepaltable[FRANK_BASEPALS][768];
extern int g_lastpalettesum;

#endif
