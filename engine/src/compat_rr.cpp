// frank-redneck: compat_rr.h's definitions
// Changed on 2026-12-24 by Luke Macken, for the WiFi Pineapple Pager
#include "compat.h"
#ifdef PAGER
#include "direct.h"
#endif

int32_t display_mirror;
spriteext_t frank_spriteext[MAXSPRITES];
spritesmooth_t frank_spritesmooth[MAXSPRITES];
int8_t g_noFloorPal[MAXPALOOKUPS];

static int32_t timer_rate = 120;
static bool timer_started;
void timerInitFrank(int32_t tickspersecond) { timer_rate = tickspersecond; }
void timerSetCallbackFrank(void (*callback)(void))
{
    if (!timer_started) {
        timer_started = true;
        inittimer(timer_rate, callback);
    }
}

/* EDuke32's (build/src/common.cpp) */
int32_t FindDistance2D(int32_t x, int32_t y)
{
    x = klabs(x);
    y = klabs(y);
    if (x < y)
        swaplong(&x, &y);
    int32_t t = y + (y >> 1);
    return x - (x >> 5) - (x >> 7) + (t >> 2) + (t >> 6);
}

int32_t FindDistance3D(int32_t x, int32_t y, int32_t z)
{
    x = klabs(x);
    y = klabs(y);
    z = klabs(z >> 4); /* heights are 16 times finer (EDuke32's sepdist()) */
    if (x < y)
        swaplong(&x, &y);
    if (x < z)
        swaplong(&x, &z);
    int32_t t = y + z;
    return x - (x >> 4) + (t >> 2) + (t >> 3);
}

int32_t r_usenewaspect, newaspect_enable;
GrowArray<char *> g_defModules;
char g_modDir[260] = "/";
usermaphack_t g_loadedMapHack;
int32_t enginecompatibilitymode;
int32_t r_maxfps;
uint64_t g_frameDelay;

void fatal_exit(const char *msg)
{
    buildprintf("fatal: %s\n", msg);
    exit(1);
}

/* the game's clock in ticks (120 a second) with the fraction */
double timerGetFractionalTicks(void)
{
    return (double)getusecticks() * 120.0 / 1000000.0;
}

int32_t g_mouseClickState;
vec2_t g_mouseAbs;
LastSeenInput CONTROL_LastSeenInput = LastSeenInput::Keyboard;
float CONTROL_MouseSensitivity = 1.f;
char const *g_keyNameTable[NUMKEYS];
int32_t FX_MixRate = 22050;
int32_t AL_Stereo = 1;
float CONTROL_MouseAxesSensitivity[2] = {1.f, 1.f};
int32_t r_borderless, vsync, nogl = 1;
float g_videoSaturation = 1.f, g_videoContrast = 1.f;
int32_t numalphatabs;
char SF2_BankFile[260];

void videoFadeToBlack(int32_t moreopaque)
{
    frank_rq_flush();
#ifdef PAGER
    if (direct) {   // (as much light as those two shades leave: 17% and 44%)
        direct_fadeimage(direct_image, direct_image, 0, 0, 0, moreopaque ? 53 : 36);
        return;
    }
#endif
    uint8_t const *const shade = palookup[0] + (moreopaque ? 24 : 16) * 256;
    if (!palookup[0] || !frameplace) return;
    for (int y = 0; y < ydim; y++) {
        uint8_t *p = (uint8_t *)frameplace + y * bytesperline;
        for (int x = 0; x < xdim; x++) p[x] = shade[p[x]];
    }
}

void tileCopySection(int32_t tilenume1, int32_t sx1, int32_t sy1, int32_t xsiz, int32_t ysiz, int32_t tilenume2,
                     int32_t sx2, int32_t sy2)
{
    frank_rq_flush();
    int32_t const xsiz1 = tilesizx[tilenume1], ysiz1 = tilesizy[tilenume1];
    int32_t const xsiz2 = tilesizx[tilenume2], ysiz2 = tilesizy[tilenume2];
    if (xsiz1 <= 0 || ysiz1 <= 0 || xsiz2 <= 0 || ysiz2 <= 0)
        return;
    if (waloff[tilenume1] == 0) loadtile(tilenume1);
    if (waloff[tilenume2] == 0) loadtile(tilenume2);
    if (waloff[tilenume1] == 0 || waloff[tilenume2] == 0)
        return;
    int32_t x1 = sx1;
    for (int32_t i = 0; i < xsiz; i++)
    {
        int32_t y1 = sy1;
        for (int32_t j = 0; j < ysiz; j++)
        {
            int32_t const x2 = sx2 + i, y2 = sy2 + j;
            if (x2 >= 0 && y2 >= 0 && x2 < xsiz2 && y2 < ysiz2)
            {
                char const dat = *(char *)(waloff[tilenume1] + x1 * ysiz1 + y1);
                if ((uint8_t)dat != 255)
                    *(char *)(waloff[tilenume2] + x2 * ysiz2 + y2) = dat;
            }
            if (++y1 >= ysiz1) y1 = 0;
        }
        if (++x1 >= xsiz1) x1 = 0;
    }
}

char apptitle[256];

uint8_t *frank_editorcolors(void)
{
    static uint8_t cols[256];
    static int done;
    static const uint8_t vgapal16[16][3] = {
        {0, 0, 0}, {0, 0, 42}, {0, 42, 0}, {0, 42, 42}, {42, 0, 0}, {42, 0, 42}, {42, 21, 0}, {42, 42, 42},
        {21, 21, 21}, {21, 21, 63}, {21, 63, 21}, {21, 63, 63}, {63, 21, 21}, {63, 21, 63}, {63, 63, 21}, {63, 63, 63},
    };
    if (!done && palookup[0])
    {
        for (int i = 0; i < 16; i++)
            cols[i] = getclosestcol(vgapal16[i][0], vgapal16[i][1], vgapal16[i][2]);
        for (int i = 16; i < 256; i++)
            cols[i] = getclosestcol((i & 15) << 2, (i & 15) << 2, (i & 15) << 2);
        done = 1;
    }
    return cols;
}

static UserInput frank_ui;
static frank_userinput_t frank_fui;

frank_userinput_t *frank_getuserinput(void)
{
    (CONTROL_GetUserInput)(&frank_ui);
    frank_fui.b_advance = frank_ui.button0;
    frank_fui.b_escape = frank_ui.button1;
    frank_fui.b_return = KB_KeyDown[sc_BackSpace] || frank_ui.button1; // (or there is no way out of the help pages)
    frank_fui.dir = frank_ui.dir;
    return &frank_fui;
}

void frank_clearuserinput(void)
{
    (CONTROL_GetUserInput)(&frank_ui);
    (CONTROL_ClearUserInput)(&frank_ui);
    KB_ClearKeyDown(sc_BackSpace);
}

void CONTROL_ClearAllButtons(void)
{
    for (int i = 0; i < MAXGAMEBUTTONS; i++)
        CONTROL_ClearButton(i);
}

int32_t g_controllerSupportFlags, g_rotatespriteNoWidescreen;

uint32_t frank_crc32(const void *data, size_t length, uint32_t crc)
{
    static uint32_t table[256];
    if (!table[1])
        for (uint32_t i = 0; i < 256; i++)
        {
            uint32_t c = i;
            for (int k = 0; k < 8; k++)
                c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
    const uint8_t *p = (const uint8_t *)data;
    crc = ~crc;
    while (length--)
        crc = table[(crc ^ *p++) & 0xff] ^ (crc >> 8);
    return ~crc;
}

#ifdef FRANK_BOARD
static void *frank_xcheck(void *p, size_t n)
{
    if (!p && n)
    {
        char msg[64];
        snprintf(msg, sizeof(msg), "Out of memory (%u bytes)", (unsigned)n);
        fatal_exit(msg);
    }
    return p;
}
void *frank_xmalloc(size_t n) { return frank_xcheck(malloc(n), n); }
void *frank_xcalloc(size_t n, size_t m) { return frank_xcheck(calloc(n, m), n * m); }
void *frank_xrealloc(void *p, size_t n) { return frank_xcheck(realloc(p, n), n); }
#endif
