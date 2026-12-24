// pager_snd.c - the Pager's buzzer as a sound card
//
// jfaudiolib mixes the game's voices to 16 kHz mono. A buzzer has no bass:
// next to nothing comes out of it below 1 kHz, and it is loud between 2 and
// 4 kHz. So the mix is shaped the way the Doom port does it (i_pagersound.c
// in doomgeneric-pager, where the reasons are): into a clipper, which turns
// what is too low to hear into harmonics that are not; a high-pass at 1 kHz;
// 12 dB more around 2.7 kHz; and a soft limit at full scale.
//
// Integers only: the Pager's processor has no floating point.
//
// Copyright (C) 2026 Luke Macken
// GNU General Public License version 2 or later; see GPL.TXT.

#include <pthread.h>
#include <stddef.h>
#include <string.h>

#include "pager_snd.h"

enum { Err_Warning = -2, Err_Error = -1, Err_Ok = 0, Err_Uninitialised, Err_NoDevice };

static int error = Err_Ok;
static int initialised, playing;
static pthread_mutex_t lock;

static char *buffer;
static int division, divisions, current, used;
static void (*mix)(void);

// The Doom port puts its effects in at 1600. A voice of Duke's is about twice
// as loud to begin with, more of them play at a time, and with more than this
// the night air of the first level is as loud as a shot. Chosen by looking at
// how loud the two come out.
int pager_snd_drive = 300;

int PagerDrv_GetError(void) { return error; }

const char *PagerDrv_ErrorString(int e)
{
	switch (e) {
	case Err_Warning:
	case Err_Error:         return error < 0 ? "Buzzer: error." : PagerDrv_ErrorString(error);
	case Err_Ok:            return "Buzzer ok.";
	case Err_Uninitialised: return "Buzzer: not initialised.";
	case Err_NoDevice:      return "Buzzer: no sound device.";
	}
	return "Buzzer: unknown error.";
}

int PagerDrv_PCM_Init(int *mixrate, int *numchannels, int *samplebits, void *initdata)
{
	pthread_mutexattr_t a;

	(void)initdata;
	if (backend_snd_init() < 0) {
		error = Err_NoDevice;
		return Err_Error;
	}
	*mixrate = SND_RATE;
	*numchannels = 1;
	*samplebits = 16;
	if (!initialised) {
		pthread_mutexattr_init(&a);
		pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
		pthread_mutex_init(&lock, &a);
		pthread_mutexattr_destroy(&a);
	}
	initialised = 1;
	return Err_Ok;
}

void PagerDrv_PCM_Shutdown(void)
{
	PagerDrv_PCM_StopPlayback();
}

int PagerDrv_PCM_BeginPlayback(char *buf, int size, int divs, void (*callback)(void))
{
	if (!initialised) {
		error = Err_Uninitialised;
		return Err_Error;
	}
	PagerDrv_PCM_StopPlayback();

	buffer = buf;
	divisions = divs;
	division = size;
	current = used = 0;
	mix = callback;
	mix();
	playing = 1;
	backend_snd_start();
	return Err_Ok;
}

void PagerDrv_PCM_StopPlayback(void)
{
	if (!playing)
		return;
	backend_snd_stop();
	playing = 0;
}

void PagerDrv_PCM_Lock(void) { if (initialised) pthread_mutex_lock(&lock); }
void PagerDrv_PCM_Unlock(void) { if (initialised) pthread_mutex_unlock(&lock); }

// ---- shaping ------------------------------------------------------------------------

#define SHIFT 13                // the filters' coefficients are Q13
#define CLIP  28000

typedef struct { int32_t b0, b1, b2, a1, a2, x1, x2, y1, y2; } biquad;

// RBJ cookbook filters for 16 kHz, worked out beforehand:
//   high-pass, 1000 Hz, Q 0.7071
//   peaking,   2700 Hz, Q 1.41, +12 dB
static biquad highpass = { 6202, -12404, 6202, -11913, 4703, 0, 0, 0, 0 };
static biquad boost    = { 11470, -6931, 2714, -6931, 5992, 0, 0, 0, 0 };

static inline int32_t run(biquad *q, int32_t x)
{
	int64_t acc = (int64_t)q->b0 * x + (int64_t)q->b1 * q->x1 + (int64_t)q->b2 * q->x2
	            - (int64_t)q->a1 * q->y1 - (int64_t)q->a2 * q->y2;
	int32_t y = (int32_t)(acc >> SHIFT);

	q->x2 = q->x1; q->x1 = x;
	q->y2 = q->y1; q->y1 = y;
	return y;
}

int pager_snd_period(int16_t *out)
{
	static int quiet = SND_RATE;    // samples since the game's mix had anything in it
	int32_t drive = pager_snd_drive * 256 / 100;
	int i = 0, n, any = 0;

	PagerDrv_PCM_Lock();
	while (i < SND_PERIOD) {
		if (used == division) {
			mix();
			if (++current >= divisions)
				current = 0;
			used = 0;
		}
		n = (division - used) / 2;
		if (n > SND_PERIOD - i)
			n = SND_PERIOD - i;
		memcpy(out + i, buffer + current * division + used, n * 2);
		used += n * 2;
		i += n;
	}
	PagerDrv_PCM_Unlock();

	for (i = 0; i < SND_PERIOD; i++)
		any |= out[i];
	quiet = any ? 0 : quiet + SND_PERIOD;
	if (quiet > SND_RATE / 10) {
		memset(out, 0, SND_PERIOD * 2);
		return 0;               // the filters have rung out as well
	}

	for (i = 0; i < SND_PERIOD; i++) {
		int32_t y = (out[i] * drive) >> 8;

		y = y > CLIP ? CLIP : y < -CLIP ? -CLIP : y;
		y = run(&boost, run(&highpass, y));
		if (y > 23000) {
			y = 23000 + (y - 23000) / 4;
			if (y > 32767) y = 32767;
		} else if (y < -23000) {
			y = -23000 + (y + 23000) / 4;
			if (y < -32767) y = -32767;
		}
		out[i] = y;
	}
	return 1;
}
