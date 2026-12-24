// pager_game.h - what the tests want to know about the game (pager_game.c)
//
// Copyright (C) 2026 Luke Macken
// GNU General Public License version 2 or later; see GPL.TXT.

#ifndef PAGER_GAME_H
#define PAGER_GAME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t pager_state_hash(void);        // of everything that is played with
void pager_state_line(char *buf, int size);     // the player, in words

// Stands the player in sector n, looking one of four ways, with nothing able
// to hurt them. 0: it is no room (too low, or no such sector); -1: no more.
int  pager_stand(int x, int y, int angle);
int  pager_visit(int n, int way);

#ifdef __cplusplus
}
#endif

#endif
