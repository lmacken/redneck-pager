// pager_headless.c - Duke Nukem 3D without a Pager, for the tests
//
// Runs the whole game, the panel's image included, with no hardware and with
// a clock of its own: every frame takes the same time, so a run is the same
// run every time, on any machine, however slow the emulator is. That clock
// is what these options count in: frame 0 is the first one the game shows.
//
//   --frames N          stop after N frames
//   --frametime MS      how long a frame takes (default 40, the panel's pace)
//   --keys F:KEY[:N],.. press a key at frame F, for N frames (default 3)
//   --buttons F:BUTTON[:N],..   the same for the Pager's buttons
//   --monkey SEED       press buttons at random, the same ones for a seed
//   --sweep WAYS        look into every sector of the level from its middle,
//                       WAYS ways round, for two frames each, and stop
//   --place SECTOR,WAY  start in the middle of that sector (WAY 0-3)
//   --place X,Y,ANGLE   or at that spot (ANGLE 0-2047)
//   --dump F,..         write what the panel is sent as DIR/frame-F.ppm, turned
//                       the way it is looked at
//   --dumpdir DIR       (default .)
//   --hash N            every N frames, a line with a hash of the state of the
//                       game and one of the panel's image
//   --state N           every N frames, a line about the player
//   --sndout FILE       write what the buzzer is sent, as a WAV
//   --snddrive PCT      as on the Pager
//   --marks             tell the emulator where frames start and end
//                       (tests/emu/insncount.c)
//   --vibrate           a line for each time the motor runs
//
// Copyright (C) 2026 Luke Macken
// GNU General Public License version 2 or later; see GPL.TXT.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <linux/input-event-codes.h>
#ifdef __linux__
#include <sys/prctl.h>
#endif

#include "compat.h"
#include "types.h"
#include "baselayer.h"
#include "keyboard.h"
#include "pager.h"
#include "pager_game.h"
#include "pager_snd.h"

#define PR_MARK 0x444f4f4d
enum { MARK_INIT, MARK_START, MARK_END };

// Three images in turn, as on the Pager: the one that is being drawn still has
// what was shown three frames ago, and not the last picture.
static uint16_t images[3][PANEL_W * PANEL_H] __attribute__((aligned(32)));
static uint16_t *panel = images[0];     // the one being drawn
static uint64_t vclock;                 // microseconds
static int frames;                      // shown so far
static unsigned polls;                  // looks at the clock since the last frame

static int opt_frames = -1, opt_hash, opt_state, opt_marks, opt_vibrate;
static int opt_frametime = 40000;
static unsigned opt_monkey;
static int opt_sweep;
static const char *opt_place;
static const char *opt_dumpdir = ".";
static const char *opt_sndout;

typedef struct { int at, len, what, button, down; } event;
static event *events;
static int nevents;
static int *dumps, ndumps;

// By the numbers that the kernel gives them, so that a run goes through what
// makes game keys of those on the Pager as well.
static const struct { const char *name; int code; } names[] = {
	{ "up", KEY_UP }, { "down", KEY_DOWN }, { "left", KEY_LEFT }, { "right", KEY_RIGHT },
	{ "enter", KEY_ENTER }, { "esc", KEY_ESC }, { "space", KEY_SPACE }, { "tab", KEY_TAB },
	{ "ctrl", KEY_LEFTCTRL }, { "alt", KEY_LEFTALT }, { "shift", KEY_LEFTSHIFT },
	{ "rctrl", KEY_RIGHTCTRL }, { "h", KEY_H },
	{ "f1", KEY_F1 }, { "f2", KEY_F2 }, { "f3", KEY_F3 }, { "f4", KEY_F4 }, { "f5", KEY_F5 },
	{ "f6", KEY_F6 }, { "f7", KEY_F7 }, { "f8", KEY_F8 }, { "f9", KEY_F9 }, { "f10", KEY_F10 },
	{ "f11", KEY_F11 }, { "f12", KEY_F12 },
};
static const char *buttons[PB_COUNT] =
	{ "up", "down", "left", "right", "red", "green", "power" };
static const int button_keys[PB_COUNT] =
	{ KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, BTN_SOUTH, BTN_EAST, KEY_POWER };

static void die(const char *what, const char *arg)
{
	fprintf(stderr, "redneck: %s: %s\n", what, arg);
	exit(2);
}

static int key_code(const char *name)
{
	static const char *rows[] = { "1234567890-=", "qwertyuiop[]", "asdfghjkl;'`", "\\zxcvbnm,./" };
	static const int first[] = { 0x02, 0x10, 0x1e, 0x2b };
	unsigned i;
	const char *p;

	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
		if (!strcasecmp(name, names[i].name))
			return names[i].code;
	if (name[0] && !name[1])
		for (i = 0; i < 4; i++)
			if ((p = strchr(rows[i], name[0])))
				return first[i] + (int)(p - rows[i]);
	die("no such key", name);
	return 0;
}

static int button_code(const char *name)
{
	int i;

	for (i = 0; i < PB_COUNT; i++)
		if (!strcasecmp(name, buttons[i]))
			return i;
	die("no such button", name);
	return 0;
}

static void add_events(char *list, int button)
{
	char *item, *save = NULL;

	for (item = strtok_r(list, ",", &save); item; item = strtok_r(NULL, ",", &save)) {
		char name[32];
		int at, len = 3;

		if (sscanf(item, "%d:%31[^:]:%d", &at, name, &len) < 2)
			die("not FRAME:NAME[:FRAMES]", item);
		events = realloc(events, (nevents + 1) * sizeof(*events));
		events[nevents].at = at;
		events[nevents].len = len;
		events[nevents].button = button;
		events[nevents].down = 0;
		events[nevents++].what = button ? button_code(name) : key_code(name);
	}
}

int backend_args(int argc, char **argv)
{
	int i, n = 1;

	for (i = 1; i < argc; i++) {
		char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL, *s;

		if (strncmp(a, "--", 2)) { argv[n++] = a; continue; }
		if (!strcmp(a, "--marks")) { opt_marks = 1; continue; }
		if (!strcmp(a, "--vibrate")) { opt_vibrate = 1; continue; }
		if (!v) die("no value for", a);
		i++;
		if (!strcmp(a, "--frames")) opt_frames = atoi(v);
		else if (!strcmp(a, "--frametime")) opt_frametime = atof(v) * 1000;
		else if (!strcmp(a, "--keys")) add_events(strdup(v), 0);
		else if (!strcmp(a, "--buttons")) add_events(strdup(v), 1);
		else if (!strcmp(a, "--monkey")) opt_monkey = atoi(v);
		else if (!strcmp(a, "--sweep")) opt_sweep = atoi(v);
		else if (!strcmp(a, "--place")) opt_place = v;
		else if (!strcmp(a, "--hash")) opt_hash = atoi(v);
		else if (!strcmp(a, "--state")) opt_state = atoi(v);
		else if (!strcmp(a, "--dumpdir")) opt_dumpdir = v;
		else if (!strcmp(a, "--sndout")) opt_sndout = v;
		else if (!strcmp(a, "--snddrive")) pager_snd_drive = atoi(v);
		else if (!strcmp(a, "--dump")) {
			for (s = strtok(strdup(v), ","); s; s = strtok(NULL, ",")) {
				dumps = realloc(dumps, (ndumps + 1) * sizeof(int));
				dumps[ndumps++] = atoi(s);
			}
		} else die("no such option", a);
	}
	return n;
}

static void mark(int kind)
{
#ifdef __linux__
	if (opt_marks)
		prctl(PR_MARK, kind, frames, 0, 0);
#endif
}

// ---- sound -------------------------------------------------------------------------

static FILE *wav;
static uint32_t wav_samples;
static int snd_on;
static uint64_t snd_due;                // in samples * 1000000

static void wav_header(void)
{
	uint32_t bytes = wav_samples * 2, v[11] = {
		0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00010001,
		SND_RATE, SND_RATE * 2, 0x00100002, 0x61746164, bytes };

	fseek(wav, 0, SEEK_SET);
	fwrite(v, 4, 11, wav);          // little-endian, as the Pager and x86 are
}

int backend_snd_init(void)
{
	if (opt_sndout && !wav) {
		wav = fopen(opt_sndout, "wb");
		if (!wav) die("cannot write", opt_sndout);
		wav_header();
	}
	return 0;
}

void backend_snd_start(void) { snd_on = 1; }
void backend_snd_stop(void) { snd_on = 0; }

static void sound_advance(unsigned us)
{
	int16_t out[SND_PERIOD];

	if (!snd_on) return;
	snd_due += (uint64_t)us * SND_RATE;
	while (snd_due >= (uint64_t)SND_PERIOD * 1000000) {
		snd_due -= (uint64_t)SND_PERIOD * 1000000;
		pager_snd_period(out);
		if (wav) {
			fwrite(out, 2, SND_PERIOD, wav);
			wav_samples += SND_PERIOD;
		}
	}
}

// ---- the rest ------------------------------------------------------------------------

void backend_init(void)
{
	setvbuf(stdout, NULL, _IOLBF, 0);
	mark(MARK_INIT);
	mark(MARK_START);
}

void backend_exit(void)
{
	if (wav) {
		wav_header();
		fclose(wav);
		wav = NULL;
	}
	fflush(stdout);
}

static void next_frame(void)
{
	char line[512];

	frames++;
	polls = 0;
	if (opt_frames >= 0 && frames >= opt_frames) {
		pager_state_line(line, sizeof(line));
		printf("end %d %s\n", frames, line);
		exit(0);
	}
}

uint64_t backend_usec(void)
{
	// The game sometimes waits, for the clock or a key or for the end of a
	// sound, without showing anything. Time has to pass then too, but not
	// while it is only busy with a frame. The panel goes on showing what it
	// did, and that counts as frames.
	static int idle;

	if (++polls > 20000 && polls % 100 == 0) {
		vclock += 1000;
		sound_advance(1000);
		if ((idle += 1000) >= opt_frametime) {
			unsigned p = polls;
			idle = 0;
			next_frame();
			polls = p;
		}
	}
	return vclock;
}

static unsigned monkey_rand(void)
{
	static unsigned s;

	if (!s) s = opt_monkey * 2654435761u + 1;
	s ^= s << 13; s ^= s >> 17; s ^= s << 5;
	return s;
}

static void monkey(void)
{
	// mostly forward and shooting: a monkey that only fidgets sees one room
	static const unsigned char pick[] = {
		PB_UP, PB_UP, PB_UP, PB_UP, PB_DOWN, PB_LEFT, PB_LEFT, PB_RIGHT, PB_RIGHT,
		PB_RED, PB_RED, PB_RED, PB_GREEN, PB_GREEN, PB_GREEN, PB_POWER };
	static int until[PB_COUNT];
	int i, b;

	for (i = 0; i < PB_COUNT; i++)
		if (until[i] && frames >= until[i]) {
			until[i] = 0;
			pager_button(i, 0, vclock / 1000);
		}
	if (monkey_rand() % 4 == 0) {
		b = pick[monkey_rand() % sizeof(pick)];
		if (!until[b]) {
			until[b] = frames + 1 + monkey_rand() % (b == PB_UP ? 60 : 15);
			pager_button(b, 1, vclock / 1000);
		}
	}
}

void backend_poll(void)
{
	static int done = -1;
	int i;

	if (done == frames)
		return;
	done = frames;
	for (i = 0; i < nevents; i++) {
		event *e = &events[i];
		int on = frames >= e->at && frames < e->at + e->len;

		if (on == e->down) continue;
		e->down = on;
		pager_event(!e->button, e->button ? button_keys[e->what] : e->what, on, vclock / 1000);
	}
	if (opt_monkey)
		monkey();
}

uint16_t *backend_frame(void) { return panel; }

static uint32_t panel_hash(void)
{
	uint32_t h = 2166136261u;
	int i;

	for (i = 0; i < PANEL_W * PANEL_H; i++)
		h = (h ^ panel[i]) * 16777619u;
	return h;
}

static void dump(void)
{
	char name[512];
	static unsigned char row[PAGER_XDIM * 3];
	int x, y;
	FILE *f;

	snprintf(name, sizeof(name), "%s/frame-%d.ppm", opt_dumpdir, frames);
	f = fopen(name, "wb");
	if (!f) die("cannot write", name);
	fprintf(f, "P6\n%d %d\n255\n", PAGER_XDIM, PAGER_YDIM);
	for (y = 0; y < PAGER_YDIM; y++) {
		for (x = 0; x < PAGER_XDIM; x++) {
			unsigned v = panel[x * PANEL_W + PANEL_W - 1 - y];
			row[x * 3]     = (v >> 11) * 255 / 31;
			row[x * 3 + 1] = ((v >> 5) & 63) * 255 / 63;
			row[x * 3 + 2] = (v & 31) * 255 / 31;
		}
		fwrite(row, 1, sizeof(row), f);
	}
	fclose(f);
}

void backend_present(void)
{
	static int turn;
	char line[512];
	int i;

	sound_advance(opt_frametime);
	mark(MARK_END);
	if (opt_hash && frames % opt_hash == 0)
		printf("hash %d %d %08x %08x\n", frames, pager_tics, pager_state_hash(), panel_hash());
	if (opt_state && frames % opt_state == 0) {
		pager_state_line(line, sizeof(line));
		printf("state %d %s\n", frames, line);
	}
	for (i = 0; i < ndumps; i++)
		if (dumps[i] == frames)
			dump();
	turn = (turn + 1) % 3;
	panel = images[turn];
	vclock += opt_frametime;
	next_frame();
	mark(MARK_START);
}

// The next view of the sweep, once the game is under way.
static void sweep(void)
{
	static int sector, way, views, next;
	int r;

	if (pager_in_menu() || pager_tics < 30 || frames < next) return;
	while ((r = pager_visit(sector, way)) == 0)
		sector++;
	if (r < 0) {
		printf("sweep: %d views\n", views);
		opt_frames = frames;
		return;
	}
	views++;
	next = frames + 2;
	if (++way >= opt_sweep) {
		way = 0;
		sector++;
	}
}

void backend_tic(void)
{
	int sector, way, x, y, angle, ok;

	if (opt_sweep)
		sweep();
	if (opt_place && !pager_in_menu() && pager_tics >= 30) {
		if (sscanf(opt_place, "%d,%d,%d", &x, &y, &angle) == 3)
			ok = pager_stand(x, y, angle);
		else
			ok = sscanf(opt_place, "%d,%d", &sector, &way) == 2 && pager_visit(sector, way) == 1;
		if (!ok)
			die("cannot stand there", opt_place);
		opt_place = NULL;
	}
}

void backend_vibrate(int ms)
{
	if (opt_vibrate)
		printf("vibrate %d %d\n", frames, ms);
}
