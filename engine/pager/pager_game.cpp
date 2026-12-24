// pager_game.cpp - the part of the Pager port that looks into the game
//
// Copyright (C) 2026 Luke Macken
// GNU General Public License version 2 or later; see GPL.TXT.

#include "duke3d.h"
#include "menus.h"
#include "pager.h"
#include "pager_game.h"
#include "direct.h"

int pager_tics;

// (compat_rr.h wants one; the Pager's brightness is in the palette)
extern "C" int gammabrightness;
int gammabrightness;

// The C library's rand() is different on the Pager and on the machine the
// tests' other builds run on, and the game uses it for a few things. This
// one is the same everywhere (-Drand=pager_rand, Makefile.pager).
extern "C" int pager_rand(void)
{
	static uint32_t seed = 1;

	seed = seed * 1103515245u + 12345u;
	return (seed >> 16) & 0x7fff;
}

static DukePlayer_t *me(void) { return g_player[myconnectindex].ps; }

int pager_in_menu(void)
{
	// (it is asked before there is a player as well)
	int gm = me() ? me()->gm : 0;

	// a title, a menu, the end of a level or a question over the game
	return (gm & (MODE_MENU | MODE_DEMO)) || !(gm & MODE_GAME);
}

int pager_weapon_ready(void)
{
	DukePlayer_t const *p = me();

	// (what P_HandleSharedKeys() in sector.cpp asks before it changes the weapon)
	return p->last_pissed_time <= 26 * 218 && !p->show_empty_weapon && !p->kickback_pic &&
		!p->quick_kick && !p->access_incs && !p->knee_incs && sprite[p->i].xrepeat > 8 &&
		(!p->weapon_pos || (p->holster_weapon && p->weapon_pos == WEAPON_POS_LOWER));
}

void pager_game_tic(void)
{
	static int health = -1;
	DukePlayer_t const *p = me();
	int now = (unsigned)p->i < MAXSPRITES ? sprite[p->i].extra : 0;

	pager_tics++;
	// a hit is felt, and a bad one for longer
	if (!(p->gm & MODE_DEMO) && now < health && health - now < 1000)
		backend_vibrate(now <= 0 ? 400 : 40 + 6 * min(health - now, 30));
	health = now;
	backend_tic();
}

// Draw it straight into the panel's image, if it is going to fill it.
void pager_view(void)
{
	if (ud.overhead_on == 2 || windowx1 > 0 || windowy1 > 0 ||
	    windowx2 < xdim - 1 || windowy2 < ydim - 1)
		return;
	// (Outside the map the game draws no view, and what was there stays. The
	// help pages are not as wide as the screen, and it stays beside them.)
	direct_begin(g_player[screenpeek].ps->cursectnum < 0 || ud.show_help);
}

extern "C" void frank_demo_mark(int, const char *) { }  // (frank-redneck's benchmark)

// The scripts have been read: they have words for keys that the Pager does not
// have, and the demo's name episodes that are not in it.
void pager_quotes(void)
{
	for (int i = 0; i < g_volumeCnt; i++) {
		char const *map = g_mapInfo[i * MAXLEVELS].filename;
		int f = map ? kopen4loadfrommod(map, 0) : -1;

		if (f >= 0) kclose(f);
		else g_volumeFlags[i] |= EF_HIDEFROMSP;
	}

	static const struct { const char *was, *is; } say[] = {
		{ "PRESS F1 FER HELP", "RED AND GREEN IS THE MENU" },
		{ "PRESS F1 FOR HELP", "RED AND GREEN IS THE MENU" },
		{ "PRESS SPACE TO RESTART LEVEL", "PRESS GREEN TO RESTART LEVEL" },
		{ "WHACK A KEY TO KILL AGAIN!", "WHACK GREEN TO KILL AGAIN!" },
	};

	for (int i = 0; i < MAXQUOTES; i++)
		for (auto const &s : say)
			if (apStrings[i] && !Bstrcasecmp(apStrings[i], s.was))
				Bstrncpyz(apStrings[i], s.is, MAXQUOTELEN);
}

// ---- for the tests -----------------------------------------------------------------

static uint32_t hash;

static void mix(int v)
{
	hash = (hash ^ (uint32_t)v) * 16777619u;
	hash ^= hash >> 15;
}

uint32_t pager_state_hash(void)
{
	DukePlayer_t const *p = me();
	int i;

	hash = 2166136261u;
	mix(randomseed);
	for (i = 0; i < MAXSPRITES; i++) {
		spritetype const *s = &sprite[i];
		if (s->statnum == MAXSTATUS) continue;
		mix(i); mix(s->x); mix(s->y); mix(s->z);
		mix(s->picnum); mix(s->cstat); mix(s->sectnum); mix(s->statnum);
		mix(s->ang); mix(s->xvel); mix(s->zvel); mix(s->extra); mix(s->owner);
	}
	for (i = 0; i < numsectors; i++) {
		mix(sector[i].floorz); mix(sector[i].ceilingz);
		mix(sector[i].lotag); mix(sector[i].floorshade);
	}
	for (i = 0; i < numwalls; i++) {
		mix(wall[i].x); mix(wall[i].y); mix(wall[i].picnum); mix(wall[i].cstat);
	}
	mix(p->pos.x); mix(p->pos.y); mix(p->pos.z); mix(p->q16ang); mix(p->q16horiz);
	mix(p->curr_weapon); mix(p->cursectnum);
	for (i = 0; i < MAX_WEAPONS; i++) mix(p->ammo_amount[i]);
	return hash;
}

// How many ceilings and floors are not where they were when first asked:
// doors that have been opened, lifts under way.
static int moved_sectors(void)
{
	static int *was, was_n, was_level;
	int i, n = 0, level = ud.volume_number * 100 + ud.level_number + 1;

	if (!(me()->gm & MODE_GAME)) return 0;
	if (was_n != numsectors || was_level != level) {
		was = (int *)realloc(was, numsectors * 2 * sizeof(int));
		was_n = numsectors;
		was_level = level;
		for (i = 0; i < numsectors; i++) {
			was[i * 2] = sector[i].floorz;
			was[i * 2 + 1] = sector[i].ceilingz;
		}
	}
	for (i = 0; i < numsectors; i++)
		n += was[i * 2] != sector[i].floorz || was[i * 2 + 1] != sector[i].ceilingz;
	return n;
}

void pager_state_line(char *buf, int size)
{
	DukePlayer_t const *p = me();
	int health = (unsigned)p->i < MAXSPRITES ? sprite[p->i].extra : 0;

	snprintf(buf, size, "tics=%d gm=%d menu=%d level=E%dL%d x=%d y=%d z=%d ang=%d sect=%d "
		"health=%d weapon=%d ammo=%d kills=%d jump=%d eye=%d moving=%d doors=%d item=%d map=%d",
		pager_tics, p->gm, (p->gm & MODE_MENU) ? (int)g_currentMenu : -1,
		ud.volume_number + 1, ud.level_number + 1,
		p->pos.x, p->pos.y, p->pos.z, fix16_to_int(p->q16ang), p->cursectnum, health,
		p->curr_weapon, p->ammo_amount[max<int>(p->curr_weapon, 0)], p->actors_killed,
		p->jumping_counter, p->truefz - p->pos.z, g_animateCnt, moved_sectors(),
		p->inven_icon, ud.overhead_on);
}

static void stand(int n, int x, int y, int angle)
{
	DukePlayer_t *p = me();

	ud.god = 1;
	p->timebeforeexit = 0;
	p->pos.x = p->opos.x = p->bobpos.x = x;
	p->pos.y = p->opos.y = p->bobpos.y = y;
	p->pos.z = p->opos.z = getflorzofslope(n, x, y) - PHEIGHT;
	p->vel.x = p->vel.y = p->vel.z = 0;
	p->cursectnum = n;
	p->q16ang = p->oq16ang = fix16_from_int(angle & 2047);
	p->q16horiz = p->oq16horiz = F16(100);
	vec3_t at = { x, y, getflorzofslope(n, x, y) };
	setsprite(p->i, &at);
}

int pager_stand(int x, int y, int angle)
{
	int n;

	for (n = 0; n < numsectors; n++)
		if (inside(x, y, n) == 1) {
			stand(n, x, y, angle);
			return 1;
		}
	return 0;
}

int pager_visit(int n, int way)
{
	int i, w, x = 0, y = 0;

	if (n >= numsectors) return -1;
	if (sector[n].floorz - sector[n].ceilingz < PHEIGHT + (8 << 8)) return 0;
	for (i = 0; i < numsectors; i++)
		if ((uint16_t)sector[i].lotag == 65535) sector[i].lotag = 0; // no way out of the level

	for (i = 0; i < sector[n].wallnum; i++) {
		x += (wall[sector[n].wallptr + i].x - wall[sector[n].wallptr].x) / sector[n].wallnum;
		y += (wall[sector[n].wallptr + i].y - wall[sector[n].wallptr].y) / sector[n].wallnum;
	}
	x += wall[sector[n].wallptr].x;
	y += wall[sector[n].wallptr].y;
	// the middle of a sector with a bend or a hole can be outside it: step
	// in from the middle of a wall then
	for (i = 0; inside(x, y, n) != 1 && i < sector[n].wallnum; i++) {
		int dx, dy;

		w = sector[n].wallptr + i;
		dx = wall[wall[w].point2].x - wall[w].x;
		dy = wall[wall[w].point2].y - wall[w].y;
		x = wall[w].x + dx / 2 - ksgn(dy) * 32;
		y = wall[w].y + dy / 2 + ksgn(dx) * 32;
	}
	if (inside(x, y, n) != 1) return 0;

	stand(n, x, y, way * 512 + 256);
	return 1;
}

// ---- the CD's music: there is none on a buzzer --------------------------------------

extern "C" {
int frank_cd_play(int) { return 1; }     // no such track
void frank_cd_stop(void) { }
void frank_cd_pause(int) { }
int frank_cd_active(void) { return 0; }
void frank_cd_volume(int) { }
}
