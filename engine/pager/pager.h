// pager.h - Redneck Rampage on the Hak5 WiFi Pineapple Pager
//
// The base layer the Build engine runs on (what sdlayer2.c is on a desktop)
// is split in two:
//
//   pager_layer.c     what is the same everywhere: start, clock, keys, frames
//   a backend         the panel, the buttons and the time:
//     pager_device.c    /dev/fb0, /dev/input, the real clock
//     pager_headless.c  no hardware, a virtual clock, scripted input: the tests
//
// and shares pager_blit.c (picture to panel), pager_buttons.c (what the six
// buttons do) and pager_game.cpp (what needs to look into the game).
//
// Copyright (C) 2026 Luke Macken
// GNU General Public License version 2 or later; see GPL.TXT.

#ifndef PAGER_H
#define PAGER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The panel as the kernel sees it: portrait. It is mounted a quarter turn
// round, so the game's picture is 480 wide and 222 high.
#define PANEL_W 222
#define PANEL_H 480
#define PAGER_XDIM PANEL_H
#define PAGER_YDIM PANEL_W

// ---- pager_layer.c, for the backends ------------------------------------------

// A key goes down or up. code: the scan code the game knows (keyboard.h, sc_*).
void pager_key(int code, int down);

// ---- the backend ---------------------------------------------------------------

// Takes its own options out of argv (they start with two dashes) and
// returns how many are left.
int  backend_args(int argc, char **argv);
void backend_init(void);                    // panel and input ready, or exit
void backend_exit(void);                    // give them back; may be called twice
uint64_t backend_usec(void);                // time since some moment
void backend_poll(void);                    // calls pager_event
uint16_t *backend_frame(void);              // PANEL_W x PANEL_H to draw into
void backend_present(void);                 // that image is finished
void backend_tic(void);                     // the game has moved by one tic
void backend_vibrate(int ms);

// ---- pager_blit.c --------------------------------------------------------------

extern uint16_t pager_pal16[256];           // the palette in the panel's colours
void pager_setpalette(const unsigned char *rgbx, int stride);
// src is 480x222, pitch bytes a row
void pager_blit(const unsigned char *src, int pitch, uint16_t *panel);

// ---- pager_buttons.c -----------------------------------------------------------

enum { PB_UP, PB_DOWN, PB_LEFT, PB_RIGHT, PB_RED, PB_GREEN, PB_POWER, PB_COUNT };
void pager_event(int keyboard, int code, int down, unsigned now_ms); // Linux's KEY_*, BTN_*
void pager_button(int button, int down, unsigned now_ms);
void pager_buttons_tick(unsigned now_ms);

// ---- pager_game.cpp --------------------------------------------------------------

extern int pager_tics;                      // tics played since the program started
int  pager_in_menu(void);                   // the buttons work a menu, or a question
int  pager_weapon_ready(void);               // it can be changed now
void pager_game_tic(void);                  // called by the game after each tic
void pager_quotes(void);                    // and once it has read its scripts
void pager_view(void);                      // and before it draws a level for the screen

#ifdef __cplusplus
}
#endif

#endif
