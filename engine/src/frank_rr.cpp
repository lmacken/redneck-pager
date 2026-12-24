// frank-redneck: what the game needs from the port, on the board and the
// host alike: the build stamp, Duke 64's few globals and calls (REALITY is
// 0: never used), the demo's close and the console's memory report
//
// Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
// SPDX-License-Identifier: GPL-2.0-or-later

#include "duke3d.h"
#include "demo.h"

const char *s_buildRev = "frank-redneck";

int rt_boardnum, rt_levelnum;
int16_t rt_soundrate[1];
void RT_FreeSoundSlotId(int) { }

void G_AddDef(const char *) { }

extern "C" {
// a demo being recorded (-r) is closed before the host build exits
// (FRANK_QUIT_AT)
void frank_demo_close(void)
{
    if (ud.recstat == 1)
        G_CloseDemoWrite();
}

// the console's memlog: the engine cache (cache1d) in use, locked and
// unlocked (the unlocked part is what allocache may throw out)
typedef struct { void **hand; size_t leng; unsigned char *lock; } frank_cactype;
extern int cacnum;
extern frank_cactype cac[];

void frank_resource_totals(int *locked, int *purgeable)
{
    *locked = *purgeable = 0;
    for (int i = 0; i < cacnum; i++)
    {
        if (!cac[i].hand) continue;
        if (*cac[i].lock >= 200) *locked += (int)cac[i].leng;
        else *purgeable += (int)cac[i].leng;
    }
}
}
