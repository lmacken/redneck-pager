// pager_buttons.c - six buttons for a game that wants a keyboard
//
//   D-pad               move and turn
//   Red                 fire, whatever else is held
//   Green, tapped       open doors, press switches; start again when dead
//   Green + left/right  sidestep
//   Green + up          jump (and go on walking forward)
//   Green + down        crouch, and again to stand up
//   Power, tapped       next weapon
//   Power + down        previous weapon
//   Power + left/right  choose an inventory item
//   Power, held         use it, when Power is let go
//   Power + up          map
//   Green + Power       quick save       } with no direction held: in a fight
//   Red + Green at once menu             } they are what they are above
//
// In a menu: the D-pad chooses, Green takes, Red goes back.
//
// Takes the buttons as events with a time and gives the game key presses,
// by the names its default configuration has for them. No hardware in here:
// the tests press the same buttons.
//
// Copyright (C) 2026 Luke Macken
// GNU General Public License version 2 or later; see GPL.TXT.

#include <linux/input-event-codes.h>

#include "pager.h"
#include "compat.h"
#include "types.h"
#include "baselayer.h"
#include "keyboard.h"

#define TAP_MS   120    // how long a key made up here stays down: three tics
#define HOLD_MS  500    // Power held this long uses the inventory
#define OPEN_MS  400    // Green let go sooner than this was a tap
#define BOTH_MS  150    // Red and Green this close together may be the menu,
#define MENU_MS  120    // and are, if no direction follows them for this long
#define STEP_MS  180    // from one change of weapon to the next, at least
#define GIVE_UP  1500   // a weapon that cannot be changed for this long stays

static int down[PB_COUNT];
static unsigned since[PB_COUNT];
static int green_used;          // Green went into a combination: no tap
static int power_used;
static int crouching;
static int both;                // Red and Green went down together, at both_at
static unsigned both_at;
static int taken[4];            // this direction went with Power: it moves nothing
static int red_off;             // Red does not fire until it is pressed again
static int steps;               // weapons to go: forward, or back if below 0
static unsigned step_at, asked_at;
static int held[256];           // game keys this file holds down
static unsigned char dir_key[4];    // the key each D-pad direction holds

static struct { int key; unsigned until; } taps[8];

static void key(int code, int on)
{
	if (held[code] == on)
		return;
	held[code] = on;
	pager_key(code, on);
}

static void tap(int code, unsigned now)
{
	int i;

	for (i = 0; i < 8; i++)
		if (!taps[i].key || taps[i].key == code)
			break;
	if (i == 8)
		return;
	taps[i].key = code;
	taps[i].until = now + TAP_MS;
	key(code, 1);
}

static void fire(void)
{
	key(sc_RightControl, down[PB_RED] && !red_off && !both && !steps);
}

// The game forgets a "next weapon" that comes during a shot or while the last
// one is still being drawn. Here it waits, and Red with it.
static void change_weapon(int way, unsigned now)
{
	if (steps < 5 && steps > -5)
		steps += way;
	asked_at = now;
}

static void weapon_tick(unsigned now)
{
	if (steps && now - step_at >= STEP_MS) {
		if (pager_weapon_ready()) {
			tap(steps > 0 ? sc_Quote : sc_SemiColon, now);
			steps -= steps > 0 ? 1 : -1;
			step_at = asked_at = now;
		} else if (now - asked_at >= GIVE_UP)
			steps = 0;
	}
	fire();
}

// what a direction means with the buttons held as they are
static int dir_meaning(int b)
{
	static const unsigned char plain[4] =
		{ sc_UpArrow, sc_DownArrow, sc_LeftArrow, sc_RightArrow };

	if (down[PB_GREEN] && !pager_in_menu()) {
		if (b == PB_LEFT) return sc_Comma;
		if (b == PB_RIGHT) return sc_Period;
	}
	return plain[b];
}

static void set_dir(int b)
{
	int want = down[b] && !taken[b] ? dir_meaning(b) : 0;

	if (dir_key[b] == want)
		return;
	if (dir_key[b])
		key(dir_key[b], 0);
	dir_key[b] = want;
	if (want)
		key(want, 1);
}

static void set_crouch(int on)
{
	crouching = on;
	key(sc_Z, on);
}

static int any_dir(void)
{
	return down[PB_UP] || down[PB_DOWN] || down[PB_LEFT] || down[PB_RIGHT];
}

static void open_menu(unsigned now)
{
	both = 0;
	green_used = power_used = red_off = 1;
	fire();
	key(sc_A, 0);
	tap(sc_Escape, now);
}

void pager_button(int b, int on, unsigned now)
{
	static const unsigned char with_power[4] =
		{ sc_Tab, 0, sc_OpenBracket, sc_CloseBracket };
	int menu = pager_in_menu(), d;

	on = !!on;
	if (b < 0 || b >= PB_COUNT || down[b] == on)
		return;
	down[b] = on;
	if (on)
		since[b] = now;

	if (menu) {
		switch (b) {
		case PB_GREEN: if (on) { green_used = 1; tap(sc_Enter, now); } break;
		case PB_RED:   if (on) tap(sc_Escape, now); break;
		case PB_POWER: if (on) power_used = 1; break;
		default:       taken[b] = 0; set_dir(b); break;
		}
		if (!on && b == PB_GREEN) key(sc_A, 0);
		return;
	}

	// Red and Green at once: the menu, unless a direction makes it firing
	// and sidestepping. Nothing is fired until that is clear.
	if (both) {
		if (!on && b != PB_POWER) {
			open_menu(now);
			return;
		}
		both = 0;
		fire();
	} else if (on && !any_dir() &&
		   ((b == PB_GREEN && down[PB_RED] && now - since[PB_RED] < BOTH_MS) ||
		    (b == PB_RED && down[PB_GREEN] && now - since[PB_GREEN] < BOTH_MS && !green_used))) {
		both = green_used = 1;
		both_at = now;
		red_off = 0;
		fire();
		return;
	}

	switch (b) {
	case PB_RED:
		red_off = 0;
		fire();
		break;

	case PB_GREEN:
		if (on) {
			green_used = 0;
			// already walking: Green is the jump
			if (down[PB_UP] && !taken[PB_UP]) {
				green_used = 1;
				if (crouching) set_crouch(0);
				key(sc_A, 1);
			}
			if (down[PB_LEFT] || down[PB_RIGHT])
				green_used = 1;
		} else {
			key(sc_A, 0);
			if (!green_used && now - since[b] < OPEN_MS)
				tap(sc_Space, now);
		}
		for (d = PB_UP; d <= PB_RIGHT; d++)
			set_dir(d);
		break;

	case PB_POWER:
		if (on) {
			power_used = 0;
			if (down[PB_GREEN] && !green_used && !any_dir()) {
				power_used = green_used = 1;
				tap(sc_F6, now);
			}
			break;
		}
		if (!power_used && now - since[b] < HOLD_MS)
			change_weapon(1, now);
		else if (!power_used)
			tap(sc_Return, now);
		for (d = PB_UP; d <= PB_RIGHT; d++) {
			taken[d] = 0;
			set_dir(d);
		}
		break;

	default:
		if (on && down[PB_POWER]) {
			power_used = taken[b] = 1;
			if (b == PB_DOWN) change_weapon(-1, now);
			else tap(with_power[b], now);
			return;
		}
		if (!on)
			taken[b] = 0;
		if (on && down[PB_GREEN]) {
			green_used = 1;
			if (b == PB_DOWN) {
				set_crouch(!crouching);
				return;
			}
			if (b == PB_UP) {
				if (crouching) set_crouch(0);
				key(sc_A, 1);
			}
		}
		if (!on && b == PB_UP)
			key(sc_A, 0);
		set_dir(b);
		break;
	}
}

// ---- what the kernel calls them ----------------------------------------------------

static int button_of(int code)
{
	switch (code) {
	case KEY_UP:    return PB_UP;
	case KEY_DOWN:  return PB_DOWN;
	case KEY_LEFT:  return PB_LEFT;
	case KEY_RIGHT: return PB_RIGHT;
	case BTN_SOUTH: return PB_RED;
	case BTN_EAST:  return PB_GREEN;
	case KEY_POWER: return PB_POWER;
	}
	return -1;
}

// A USB keyboard's keys, by the codes the game knows: Linux's are those of
// the first PC keyboards, and so are the game's, up to 88.
static int scancode_of(int code)
{
	switch (code) {
	case KEY_UP:        return 0xc8;
	case KEY_DOWN:      return 0xd0;
	case KEY_LEFT:      return 0xcb;
	case KEY_RIGHT:     return 0xcd;
	case KEY_RIGHTCTRL: return 0x9d;
	case KEY_RIGHTALT:  return 0xb8;
	case KEY_KPENTER:   return 0x9c;
	case KEY_HOME:      return 0xc7;
	case KEY_END:       return 0xcf;
	case KEY_PAGEUP:    return 0xc9;
	case KEY_PAGEDOWN:  return 0xd1;
	case KEY_INSERT:    return 0xd2;
	case KEY_DELETE:    return 0xd3;
	}
	return code <= 88 ? code : 0;
}

// A key or a button of an input device, by Linux's number for it.
void pager_event(int keyboard, int code, int on, unsigned now)
{
	int k = keyboard ? scancode_of(code) : button_of(code);

	if (keyboard && k > 0) pager_key(k, on);
	if (!keyboard && k >= 0) pager_button(k, on, now);
}

// ---- and as time goes by -----------------------------------------------------------

void pager_buttons_tick(unsigned now)
{
	static int was_menu;
	int i, menu = pager_in_menu();

	for (i = 0; i < 8; i++)
		if (taps[i].key && (int)(now - taps[i].until) >= 0) {
			key(taps[i].key, 0);
			taps[i].key = 0;
		}
	if (both && !menu && now - both_at >= MENU_MS)
		open_menu(now);
	// into a menu or out of it: nothing that was held means the same
	if (menu != was_menu) {
		was_menu = menu;
		green_used = power_used = red_off = 1;
		both = steps = 0;
		fire();
		key(sc_A, 0);
		set_crouch(0);
		for (i = PB_UP; i <= PB_RIGHT; i++) {
			taken[i] = 0;
			set_dir(i);
		}
	}
	if (!menu)
		weapon_tick(now);
}
