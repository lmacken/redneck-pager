// A.ASM replacement using C
// Mainly by Ken Silverman, with things melded with my port by
// Jonathon Fowler (jf@jonof.id.au)
//
// "Build Engine & Tools" Copyright (c) 1993-1997 Ken Silverman
// Ken Silverman's official web site: "http://www.advsys.net/ken"
// See the included license file "BUILDLIC.TXT" for license info.
//
// This file has been modified from Ken Silverman's original release
// in 2026 by Luke Macken, for the WiFi Pineapple Pager

#include "a.h"

#ifdef USING_A_C

#include "compat.h"

int krecip(int num);	// from engine.c

#define BITSOFPRECISION 3
#define BITSOFPRECISIONPOW 8

extern int asm1, asm2, asm4, fpuasm, globalx3, globaly3;
extern intptr_t asm3;
extern void *reciptable;

static int bpl, transmode = 0;
static int glogx, glogy, gbxinc, gbyinc, gpinc;
static unsigned char *gbuf, *gpal, *ghlinepal, *gtrans;

	// The loops below work on copies of these. A byte stored through pp may be
	// a byte of any of them, for all the compiler knows, so it would load each
	// one again for every pixel.

#ifdef PAGER
#include "direct_draw.h"
	// While the picture is the panel's image, each hands over to its twin there.
#define DIRECT(call) if (direct) { call; return; }
#else
#define DIRECT(call)
#endif

	//Global variable functions
void setvlinebpl(int dabpl) { bpl = dabpl; }
void fixtransluscence(void *datransoff) { gtrans = (unsigned char *)datransoff; }
void settransnormal(void) { transmode = 0; }
void settransreverse(void) { transmode = 1; }


	//Ceiling/floor horizontal line functions
void sethlinesizes(int logx, int logy, void *bufplc)
	{ glogx = logx; glogy = logy; gbuf = (unsigned char *)bufplc; }
void setpalookupaddress(void *paladdr) { ghlinepal = (unsigned char *)paladdr; }
void setuphlineasm4(int bxinc, int byinc) { gbxinc = bxinc; gbyinc = byinc; }
void hlineasm4(int cnt, int skiploadincs, int paloffs, unsigned int by, unsigned int bx, void *p)
{
	const unsigned char *palptr, *buf = gbuf;
	const int logy = glogy, shx = 32-glogx, shy = 32-glogy;
	int bxinc, byinc;
	unsigned char *pp;

	if (!skiploadincs) { gbxinc = asm1; gbyinc = asm2; }
	bxinc = gbxinc; byinc = gbyinc;
	DIRECT(direct_hline(p, cnt+1, LEFT, direct_hlinepal, buf, bx, -bxinc, by, -byinc, glogx, glogy, SOLID))
	palptr = &ghlinepal[paloffs];
	pp = (unsigned char *)p;
	for(;cnt>=0;cnt--)
	{
		*pp = palptr[buf[((bx>>shx)<<logy)+(by>>shy)]];
		bx -= bxinc;
		by -= byinc;
		pp--;
	}
}


	//Sloped ceiling/floor vertical line functions
void setupslopevlin(int logylogx, void *bufplc, int pinc)
{
	glogx = (logylogx&255); glogy = (logylogx>>8);
	gbuf = (unsigned char *)bufplc; gpinc = pinc;
}
void slopevlin(void *p, int i, void *slopaloffs, int cnt, int bx, int by)
{
	const unsigned char *buf = gbuf;
	const int logy = glogy, shx = 32-glogx, shy = 32-glogy, pinc = gpinc;
	const int x3 = globalx3, y3 = globaly3;
	intptr_t *slopalptr;
	int bz, bzinc;
	unsigned int u, v;
	unsigned char *pp;

	bz = (int)asm3; bzinc = (asm1>>3);
	slopalptr = (intptr_t *)slopaloffs;
#ifdef PAGER
	if (direct)
	{
		uint16_t *to = (uint16_t *)p;
		int half = direct_odd(to)*2;
		for(;cnt>0;cnt--)
		{
			i = krecip(bz>>6); bz += bzinc;
			u = bx+x3*i;
			v = by+y3*i;
			*to++ = COLOUR((const char *)slopalptr[0]+half, buf[((u>>shx)<<logy)+(v>>shy)]);
			half ^= 2;
			slopalptr--;
		}
		return;
	}
#endif
	pp = (unsigned char *)p;
	for(;cnt>0;cnt--)
	{
		i = krecip(bz>>6); bz += bzinc;
		u = bx+x3*i;
		v = by+y3*i;
		*pp = *(unsigned char *)(slopalptr[0]+buf[((u>>shx)<<logy)+(v>>shy)]);
		slopalptr--;
		pp += pinc;
	}
}


	//Wall,face sprite/wall sprite vertical line functions
void setupvlineasm(int neglogy) { glogy = neglogy; }
void vlineasm1(int vinc, void *paloffs, int cnt, unsigned int vplc, void *bufplc, void *p)
{
	const unsigned char *buf = (const unsigned char *)bufplc;
	const unsigned char *pal = (const unsigned char *)paloffs;
	const int logy = glogy, pitch = bpl;
	unsigned char *pp;

	DIRECT(direct_vline(p, cnt+1, pal, buf, vplc, vinc, logy, SOLID))
	pp = (unsigned char *)p;
	for(;cnt>=0;cnt--)
	{
		*pp = pal[buf[vplc>>logy]];
		pp += pitch;
		vplc += vinc;
	}
}

void setupmvlineasm(int neglogy) { glogy = neglogy; }
void mvlineasm1(int vinc, void *paloffs, int cnt, unsigned int vplc, void *bufplc, void *p)
{
	const unsigned char *buf = (const unsigned char *)bufplc;
	const unsigned char *pal = (const unsigned char *)paloffs;
	const int logy = glogy, pitch = bpl;
	unsigned char ch, *pp;

	DIRECT(direct_vline(p, cnt+1, pal, buf, vplc, vinc, logy, MASKED))
	pp = (unsigned char *)p;
	for(;cnt>=0;cnt--)
	{
		ch = buf[vplc>>logy]; if (ch != 255) *pp = pal[ch];
		pp += pitch;
		vplc += vinc;
	}
}

void setuptvlineasm(int neglogy) { glogy = neglogy; }
void tvlineasm1(int vinc, void *paloffs, int cnt, unsigned int vplc, void *bufplc, void *p)
{
	const unsigned char *buf = (const unsigned char *)bufplc;
	const unsigned char *pal = (const unsigned char *)paloffs;
	const unsigned char *trans = gtrans;
	const int logy = glogy, pitch = bpl;
	unsigned char ch, *pp;

	DIRECT(if (transmode) direct_vline(p, cnt+1, pal, buf, vplc, vinc, logy, THIN);
		else direct_vline(p, cnt+1, pal, buf, vplc, vinc, logy, THICK))
	pp = (unsigned char *)p;
	if (transmode)
	{
		for(;cnt>=0;cnt--)
		{
			ch = buf[vplc>>logy];
			if (ch != 255) *pp = trans[(*pp)+(pal[ch]<<8)];
			pp += pitch;
			vplc += vinc;
		}
	}
	else
	{
		for(;cnt>=0;cnt--)
		{
			ch = buf[vplc>>logy];
			if (ch != 255) *pp = trans[((*pp)<<8)+pal[ch]];
			pp += pitch;
			vplc += vinc;
		}
	}
}

	//Floor sprite horizontal line functions
void msethlineshift(int logx, int logy) { glogx = logx; glogy = logy; }
void mhline(void *bufplc, unsigned int bx, int cntup16, int junk, unsigned int by, void *p)
{
	const unsigned char *buf = (const unsigned char *)bufplc;
	const unsigned char *pal = (const unsigned char *)asm3;
	const int logy = glogy, shx = 32-glogx, shy = 32-glogy, xinc = asm1, yinc = asm2;
	unsigned char ch, *pp;
	(void)junk;

	DIRECT(direct_hline(p, cntup16>>16, RIGHT, pal, buf, bx, xinc, by, yinc, glogx, glogy, MASKED))
	pp = (unsigned char *)p;
	for(cntup16>>=16;cntup16>0;cntup16--)
	{
		ch = buf[((bx>>shx)<<logy)+(by>>shy)];
		if (ch != 255) *pp = pal[ch];
		bx += xinc;
		by += yinc;
		pp++;
	}
}

void tsethlineshift(int logx, int logy) { glogx = logx; glogy = logy; }
void thline(void *bufplc, unsigned int bx, int cntup16, int junk, unsigned int by, void *p)
{
	const unsigned char *buf = (const unsigned char *)bufplc;
	const unsigned char *pal = (const unsigned char *)asm3;
	const unsigned char *trans = gtrans;
	const int logy = glogy, shx = 32-glogx, shy = 32-glogy, xinc = asm1, yinc = asm2;
	unsigned char ch, *pp;
	(void)junk;

	DIRECT(if (transmode) direct_hline(p, cntup16>>16, RIGHT, pal, buf, bx, xinc, by, yinc, glogx, glogy, THIN);
		else direct_hline(p, cntup16>>16, RIGHT, pal, buf, bx, xinc, by, yinc, glogx, glogy, THICK))
	pp = (unsigned char *)p;
	if (transmode)
	{
		for(cntup16>>=16;cntup16>0;cntup16--)
		{
			ch = buf[((bx>>shx)<<logy)+(by>>shy)];
			if (ch != 255) *pp = trans[(*pp)+(pal[ch]<<8)];
			bx += xinc;
			by += yinc;
			pp++;
		}
	}
	else
	{
		for(cntup16>>=16;cntup16>0;cntup16--)
		{
			ch = buf[((bx>>shx)<<logy)+(by>>shy)];
			if (ch != 255) *pp = trans[((*pp)<<8)+pal[ch]];
			bx += xinc;
			by += yinc;
			pp++;
		}
	}
}


	//Rotatesprite vertical line functions
void setupspritevline(void *paloffs, int bxinc, int byinc, int ysiz)
{
	gpal = (unsigned char *)paloffs;
	gbxinc = bxinc;
	gbyinc = byinc;
	glogy = ysiz;
}
void spritevline(int bx, int by, int cnt, void *bufplc, void *p)
{
	const unsigned char *buf = (const unsigned char *)bufplc;
	const unsigned char *pal = gpal;
	const int ysiz = glogy, xinc = gbxinc, yinc = gbyinc, pitch = bpl;
	unsigned char *pp;

	DIRECT(direct_sprite(p, cnt-1, pal, buf, bx, xinc, by, yinc, ysiz, SOLID))
	pp = (unsigned char *)p;
	for(;cnt>1;cnt--)
	{
		*pp = pal[buf[(bx>>16)*ysiz+(by>>16)]];
		bx += xinc;
		by += yinc;
		pp += pitch;
	}
}

	//Rotatesprite vertical line functions
void msetupspritevline(void *paloffs, int bxinc, int byinc, int ysiz)
{
	gpal = (unsigned char *)paloffs;
	gbxinc = bxinc;
	gbyinc = byinc;
	glogy = ysiz;
}
void mspritevline(int bx, int by, int cnt, void *bufplc, void *p)
{
	const unsigned char *buf = (const unsigned char *)bufplc;
	const unsigned char *pal = gpal;
	const int ysiz = glogy, xinc = gbxinc, yinc = gbyinc, pitch = bpl;
	unsigned char ch, *pp;

	DIRECT(direct_sprite(p, cnt-1, pal, buf, bx, xinc, by, yinc, ysiz, MASKED))
	pp = (unsigned char *)p;
	for(;cnt>1;cnt--)
	{
		ch = buf[(bx>>16)*ysiz+(by>>16)];
		if (ch != 255) *pp = pal[ch];
		bx += xinc;
		by += yinc;
		pp += pitch;
	}
}

void tsetupspritevline(void *paloffs, int bxinc, int byinc, int ysiz)
{
	gpal = (unsigned char *)paloffs;
	gbxinc = bxinc;
	gbyinc = byinc;
	glogy = ysiz;
}
void tspritevline(int bx, int by, int cnt, void *bufplc, void *p)
{
	const unsigned char *buf = (const unsigned char *)bufplc;
	const unsigned char *pal = gpal;
	const unsigned char *trans = gtrans;
	const int ysiz = glogy, xinc = gbxinc, yinc = gbyinc, pitch = bpl;
	unsigned char ch, *pp;

	DIRECT(if (transmode) direct_sprite(p, cnt-1, pal, buf, bx, xinc, by, yinc, ysiz, THIN);
		else direct_sprite(p, cnt-1, pal, buf, bx, xinc, by, yinc, ysiz, THICK))
	pp = (unsigned char *)p;
	if (transmode)
	{
		for(;cnt>1;cnt--)
		{
			ch = buf[(bx>>16)*ysiz+(by>>16)];
			if (ch != 255) *pp = trans[(*pp)+(pal[ch]<<8)];
			bx += xinc;
			by += yinc;
			pp += pitch;
		}
	}
	else
	{
		for(;cnt>1;cnt--)
		{
			ch = buf[(bx>>16)*ysiz+(by>>16)];
			if (ch != 255) *pp = trans[((*pp)<<8)+pal[ch]];
			bx += xinc;
			by += yinc;
			pp += pitch;
		}
	}
}

void setupdrawslab (int dabpl, void *pal)
	{ bpl = dabpl; gpal = (unsigned char *)pal; }

void drawslab (int dx, int v, int dy, int vi, void *vptr, void *p)
{
	int x;
	unsigned char *pp, *vpptr;
	
	pp = (unsigned char *)p;
	vpptr = (unsigned char *)vptr;
	while (dy > 0)
	{
		for(x=0;x<dx;x++) *(pp+x) = gpal[(int)(*(vpptr+(v>>16)))];
		pp += bpl; v += vi; dy--;
	}
}

void stretchhline (void *p0, int u, int cnt, int uinc, void *rptr, void *p)
{
	unsigned char *pp, *rpptr, *np;
	(void)p0;

	rpptr = (unsigned char *)rptr;
	pp = (unsigned char *)p;
	np = (unsigned char *)((intptr_t)p-(cnt<<2));
	do
	{
		pp--;
		*pp = *(rpptr+(u>>16)); u -= uinc;
	} while (pp > np);
}


void mmxoverlay(void) { }

#endif
/*
 * vim:ts=4:
 */

