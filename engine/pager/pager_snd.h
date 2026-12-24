// pager_snd.h - the Pager's buzzer as a sound card
//
// Copyright (C) 2026 Luke Macken
// GNU General Public License version 2 or later; see GPL.TXT.

#ifndef PAGER_SND_H
#define PAGER_SND_H

#include <stdint.h>

#define SND_RATE   16000
#define SND_PERIOD 128          // samples: 8 ms

// ---- for jfaudiolib's table of drivers (drivers.c) ------------------------------

int  PagerDrv_GetError(void);
const char *PagerDrv_ErrorString(int error);
int  PagerDrv_PCM_Init(int *mixrate, int *numchannels, int *samplebits, void *initdata);
void PagerDrv_PCM_Shutdown(void);
int  PagerDrv_PCM_BeginPlayback(char *buffer, int size, int divisions, void (*callback)(void));
void PagerDrv_PCM_StopPlayback(void);
void PagerDrv_PCM_Lock(void);
void PagerDrv_PCM_Unlock(void);

// ---- for the backends -------------------------------------------------------------

extern int pager_snd_drive;     // percent: how hard effects go into the clipper

// The next period, mixed and shaped for the buzzer. 0: it is silent.
int pager_snd_period(int16_t *out);

// ---- the backend --------------------------------------------------------------------

int  backend_snd_init(void);    // 0: there is something to play on
void backend_snd_start(void);
void backend_snd_stop(void);

#endif
