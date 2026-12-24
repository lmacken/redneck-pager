// "Build Engine & Tools" Copyright (c) 1993-1997 Ken Silverman
// Ken Silverman's official web site: "http://www.advsys.net/ken"
// See the included license file "BUILDLIC.TXT" for license info.
//
// This file has been modified from Ken Silverman's original release
// by Jonathon Fowler (jf@jonof.id.au)
// by the EDuke32 team (development@voidpoint.com)
//
// frank-redneck: NBlood-Amiga's (frank-blood's) EDuke32 palette calls on
// JFBuild: the base palettes kept 6-bit, as JFBuild's setbrightness takes them

#include "palette.h"
#include "baselayer.h"

uint8_t basepaltable[FRANK_BASEPALS][768];
int g_lastpalettesum;

void paletteSetColorTable(int32_t id, const uint8_t *table)
{
    if ((unsigned)id >= FRANK_BASEPALS)
        return;
    uint8_t *dpal = basepaltable[id];
    for (int i = 0; i < 768; i++)
        dpal[i] = table[i] >> 2;
}

// EDuke32's flags: 4 keeps the fade (JFBuild's setbrightness clears it)
void videoSetPalette(char dabrightness, uint8_t dapalid, uint8_t flags)
{
    if (dapalid >= FRANK_BASEPALS)
        dapalid = 0;
    palette_t const fadergb = palfadergb;
    int const fadedelta = palfadedelta;
    setbrightness(dabrightness, basepaltable[dapalid], 0);
    if ((flags & 4) && fadedelta)
        setpalettefade(fadergb.r >> 2, fadergb.g >> 2, fadergb.b >> 2, fadedelta >> 2);
}

int32_t videoUpdatePalette(int32_t start, int32_t num)
{
    setpalette(start, num, NULL);
    return 0;
}

int32_t paletteSetLookupTable(int32_t palnum, const uint8_t *shtab)
{
    makepalookup(palnum, NULL, 0, 0, 0, 0); // just allocate it
    if (shtab != NULL)
        Bmemcpy(palookup[palnum], shtab, numpalookups<<8);

    return 0;
}
