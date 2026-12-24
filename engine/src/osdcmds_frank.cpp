// frank-redneck: what the game needs of osdcmds.cpp (EDuke32's console
// commands, not on the board): the cheat a console command asked for (none),
// the console's key names, the ambient light, the cheat mask.
//
// Copyright (C) 2010 EDuke32 developers and contributors
// SPDX-License-Identifier: GPL-2.0-only

#include "duke3d.h"
#include "osdcmds.h"

struct osdcmd_cheatsinfo osdcmd_cheatsinfo_stat = { -1, 0, 0 };
float r_ambientlight = 1.0, r_ambientlightrecip = 1.0;
uint32_t cl_cheatmask;

const char *const ConsoleButtons[] =
{
    "mouse1", "mouse2", "mouse3", "mouse4", "mwheelup",
    "mwheeldn", "mouse5", "mouse6", "mouse7", "mouse8"
};

int32_t registerosdcommands(void) { return 0; }
void onvideomodechange(int32_t newmode) { UNREFERENCED_PARAMETER(newmode); }
