// frank-redneck: the rest of EDuke32's engine API that Rednukem's game code
// uses (EDuke32's build/include: compat.h, build.h, vec.h, hash.h,
// collections.h), on JFBuild. Included at the end of compat.h.
#pragma once

#ifndef FORCE_INLINE
# define FORCE_INLINE inline __attribute__((always_inline))
#endif
#ifndef EXTERN_INLINE_HEADER
# define EXTERN_INLINE_HEADER static inline
#endif
#ifndef EXTERN_INLINE
# define EXTERN_INLINE static inline
#endif

typedef struct { float x, y; } vec2f_t;
typedef struct { float x, y, z; } vec3f_t;

/* EDuke32's sprite types: the same structure here */
typedef spritetype uspritetype;


typedef uspritetype const *uspriteptr_t;

typedef int32_t bssize_t;
#define TrackerCast(x) (x)
#define ATTRIBUTE(attrlist) __attribute__(attrlist)
#ifndef EDUKE32_PREDICT_TRUE
# define EDUKE32_PREDICT_TRUE(x) __builtin_expect(!!(x), 1)
#endif
#ifndef PI
# define PI 3.14159265358979323846
#endif
#define MAYBE_FCLOSE_AND_NULL(fileptr) do { if (fileptr) { fclose(fileptr); fileptr = NULL; } } while (0)

static inline int64_t tabledivide64(int64_t n, int64_t d) { return d ? n / d : 0; }
#ifndef tabledivide32
static inline int32_t tabledivide32(int32_t n, int32_t d) { return d ? n / d : 0; }
#endif
#ifndef tabledivide32_noinline
#define tabledivide32_noinline tabledivide32
#endif

/* the display: no refresh-rate query, the classic aspect */
#define refreshfreq 60.0
extern int32_t r_usenewaspect, newaspect_enable;

/* the mirror the game draws (EDuke32 tells its renderer; JFBuild's own
 * mirror code needs nothing) */
extern int32_t display_mirror;

/* EDuke32's tile sizes as vec2_16_t: JFBuild's two arrays behind a proxy,
 * read and written as tilesiz[n].x, .y */
typedef struct { int16_t x, y; } vec2_16_t;
struct frank_tilesiz_ref {
    short &x, &y;
    operator vec2_16_t() const { return vec2_16_t{x, y}; }
};
struct frank_tilesiz_t {
    frank_tilesiz_ref operator[](int n) const { return frank_tilesiz_ref{tilesizx[n], tilesizy[n]}; }
};
static const frank_tilesiz_t tilesiz = {};

/* the view window's corners, EDuke32's vec2_t pairs over JFBuild's four ints */
struct frank_winxy_t {
    int &x, &y;
};
static frank_winxy_t const windowxy1 = {windowx1, windowy1};
static frank_winxy_t const windowxy2 = {windowx2, windowy2};

#define TSPR_TEMP 99
enum {
    TSPR_FLAGS_MDHACK = 1u,
    TSPR_FLAGS_DRAW_LAST = 1u << 1u,
    TSPR_FLAGS_NO_SHADOW = 1u << 2u,
    TSPR_FLAGS_INVISIBLE_WITH_SHADOW = 1u << 3u,
};

#ifndef CSTAT_SPRITE_BLOCK
#define CSTAT_SPRITE_BLOCK (1u)
#endif
#ifndef CSTAT_SPRITE_TRANSLUCENT
#define CSTAT_SPRITE_TRANSLUCENT (1u << 1u)
#endif
#ifndef CSTAT_SPRITE_XFLIP
#define CSTAT_SPRITE_XFLIP (1u << 2u)
#endif
#ifndef CSTAT_SPRITE_YFLIP
#define CSTAT_SPRITE_YFLIP (1u << 3u)
#endif
#ifndef CSTAT_SPRITE_ALIGNMENT
#define CSTAT_SPRITE_ALIGNMENT (1u << 4u | 1u << 5u)
#endif
#ifndef CSTAT_SPRITE_ONE_SIDED
#define CSTAT_SPRITE_ONE_SIDED (1u << 6u)
#endif
#ifndef CSTAT_SPRITE_YCENTER
#define CSTAT_SPRITE_YCENTER (1u << 7u)
#endif
#ifndef CSTAT_SPRITE_BLOCK_HITSCAN
#define CSTAT_SPRITE_BLOCK_HITSCAN (1u << 8u)
#endif
#ifndef CSTAT_SPRITE_TRANSLUCENT_INVERT
#define CSTAT_SPRITE_TRANSLUCENT_INVERT (1u << 9u)
#endif
#ifndef CSTAT_SPRITE_RESERVED1
#define CSTAT_SPRITE_RESERVED1 (1u << 10u)
#endif
#ifndef CSTAT_SPRITE_RESERVED2
#define CSTAT_SPRITE_RESERVED2 (1u << 11u)
#endif
#ifndef CSTAT_SPRITE_RESERVED3
#define CSTAT_SPRITE_RESERVED3 (1u << 12u)
#endif
#ifndef CSTAT_SPRITE_RESERVED4
#define CSTAT_SPRITE_RESERVED4 (1u << 13u)
#endif
#ifndef CSTAT_SPRITE_RESERVED5
#define CSTAT_SPRITE_RESERVED5 (1u << 14u)
#endif
#ifndef CSTAT_SPRITE_INVISIBLE
#define CSTAT_SPRITE_INVISIBLE (1u << 15u)
#endif
#ifndef CSTAT_SPRITE_ALIGNMENT_FACING
#define CSTAT_SPRITE_ALIGNMENT_FACING (0)
#endif
#ifndef CSTAT_SPRITE_ALIGNMENT_WALL
#define CSTAT_SPRITE_ALIGNMENT_WALL (1u << 4u)
#endif
#ifndef CSTAT_SPRITE_ALIGNMENT_FLOOR
#define CSTAT_SPRITE_ALIGNMENT_FLOOR (1u << 5u)
#endif
#ifndef CSTAT_SPRITE_ALIGNMENT_SLOPE
#define CSTAT_SPRITE_ALIGNMENT_SLOPE (1u << 4u | 1u << 5u)
#endif
#ifndef CSTAT_SPRITE_ALIGNMENT_MASK
#define CSTAT_SPRITE_ALIGNMENT_MASK (1u << 4u | 1u << 5u)
#endif
#ifndef CSTAT_WALL_BLOCK
#define CSTAT_WALL_BLOCK (1u)
#endif
#ifndef CSTAT_WALL_BOTTOM_SWAP
#define CSTAT_WALL_BOTTOM_SWAP (1u << 1u)
#endif
#ifndef CSTAT_WALL_ALIGN_BOTTOM
#define CSTAT_WALL_ALIGN_BOTTOM (1u << 2u)
#endif
#ifndef CSTAT_WALL_XFLIP
#define CSTAT_WALL_XFLIP (1u << 3u)
#endif
#ifndef CSTAT_WALL_MASKED
#define CSTAT_WALL_MASKED (1u << 4u)
#endif
#ifndef CSTAT_WALL_1WAY
#define CSTAT_WALL_1WAY (1u << 5u)
#endif
#ifndef CSTAT_WALL_BLOCK_HITSCAN
#define CSTAT_WALL_BLOCK_HITSCAN (1u << 6u)
#endif
#ifndef CSTAT_WALL_TRANSLUCENT
#define CSTAT_WALL_TRANSLUCENT (1u << 7u)
#endif
#ifndef CSTAT_WALL_YFLIP
#define CSTAT_WALL_YFLIP (1u << 8u)
#endif
#ifndef CSTAT_WALL_TRANS_FLIP
#define CSTAT_WALL_TRANS_FLIP (1u << 9u)
#endif

#ifndef SPRITES_OF_SECT
#define SPRITES_OF_SECT(Sectnum, Iter) Iter = headspritesect[Sectnum]; Iter >= 0; Iter = nextspritesect[Iter]
#define SPRITES_OF_SECT_SAFE(Sectnum, Iter, Next) \
    Iter = headspritesect[Sectnum]; Iter >= 0 && (Next = nextspritesect[Iter], 1); Iter = Next
#endif
#ifndef SPRITES_OF
#define SPRITES_OF(Statnum, Iter) Iter = headspritestat[Statnum]; Iter >= 0; Iter = nextspritestat[Iter]
#define SPRITES_OF_STAT_SAFE(Statnum, Iter, Next) \
    Iter = headspritestat[Statnum]; Iter >= 0 && (Next = nextspritestat[Iter], 1); Iter = Next
#endif

typedef sectortype usectortype;
typedef walltype uwalltype;
typedef sectortype *usectorptr_t;

/* ---- engine calls in EDuke32's shapes, on JFBuild's ---- */

typedef struct {
    union { struct { int32_t x, y, z; }; vec3_t xyz; vec2_t xy; };
    int16_t sprite, wall, sect;
} hitdata_t;

static inline int32_t hitscan(const vec3_t *sv, int16_t sectnum, int32_t vx, int32_t vy, int32_t vz,
                              hitdata_t *hit, uint32_t cliptype)
{
    int hx, hy, hz;
    short hs, hw, hsp;
    int const r = hitscan(sv->x, sv->y, sv->z, sectnum, vx, vy, vz, &hs, &hw, &hsp, &hx, &hy, &hz, cliptype);
    hit->x = hx, hit->y = hy, hit->z = hz;
    hit->sect = hs, hit->wall = hw, hit->sprite = hsp;
    return r;
}

static inline int setsprite(int16_t spritenum, const vec3_t *pos) { return setsprite(spritenum, pos->x, pos->y, pos->z); }
static inline int setspritez(int16_t spritenum, const vec3_t *pos) { return setspritez(spritenum, pos->x, pos->y, pos->z); }

static inline int saveboard(const char *filename, const vec3_t *pos, int16_t ang, int16_t cursectnum)
{
    int x = pos->x, y = pos->y, z = pos->z;
    short a = ang, s = cursectnum;
    return saveboard((char *)filename, &x, &y, &z, &a, &s);
}

/* the game's sprite extension: what it reads of EDuke32's 64 bytes (the
 * models' flags, animation time and pitch), 8 bytes a sprite; JFBuild's own
 * spriteext keeps its name in the engine */
typedef struct {
    uint16_t flags;
    int16_t mdpitch;
    uint32_t mdanimtims;
} spriteext_t;
#define spriteext frank_spriteext
extern spriteext_t frank_spriteext[MAXSPRITES];
typedef struct { uint8_t unused; } spritesmooth_t;
#define spritesmooth frank_spritesmooth
extern spritesmooth_t frank_spritesmooth[MAXSPRITES];
typedef struct { uint8_t blend; } wallext_t;

#ifndef SPREXT_NOTMD
#define SPREXT_NOTMD 1
#endif

/* the timer: JFBuild's, started once at the rate asked for */
void timerInitFrank(int32_t tickspersecond);
void timerSetCallbackFrank(void (*callback)(void));
#undef timerInit
#undef timerSetCallback
#define timerInit timerInitFrank
#define timerSetCallback timerSetCallbackFrank
#define timerUninit() ((void)0)
#define timerGetClockRate() 120

/* the fraction of a game tic since the last one, 0..65536 */
static inline int32_t calc_smoothratio(ClockTicks totalclk, ClockTicks ototalclk, int gameTicRate)
{
    int64_t const r = (int64_t)(totalclk - ototalclk) * 65536 * gameTicRate / 120;
    return r < 0 ? 0 : r > 65536 ? 65536 : (int32_t)r;
}

/* EDuke32's common.h */
int32_t FindDistance2D(int32_t dx, int32_t dy);
int32_t FindDistance3D(int32_t dx, int32_t dy, int32_t dz);
static inline int32_t ldist(const void *s1, const void *s2)
{
    vec2_t const *a = (vec2_t const *)s1, *b = (vec2_t const *)s2;
    return FindDistance2D(a->x - b->x, a->y - b->y) + 1;
}
static inline int32_t dist(const void *s1, const void *s2)
{
    vec3_t const *a = (vec3_t const *)s1, *b = (vec3_t const *)s2;
    return FindDistance3D(a->x - b->x, a->y - b->y, a->z - b->z);
}

extern int8_t g_noFloorPal[MAXPALOOKUPS];

#ifndef Blrintf
#define Blrintf(x) ((int32_t)lrintf((x)))
#endif
#ifndef buildprint
#define buildprint(x) buildputs((x))
#endif
#define swapbufreverse copybufreverse
#define CONTROL_Started 1

/* EDuke32's containers: its hash tables (hash.h, hash.cpp) and GrowArray
 * (collections.h) */
#ifndef Xaligned_calloc
#define Xaligned_calloc(alignment, count, size) calloc((count), (size))
#endif
#ifndef Xrealloc
#define Xrealloc realloc
#endif
#ifndef HAVE_CXX11_HEADERS
#define HAVE_CXX11_HEADERS
#endif
#include <type_traits>
#include <utility>
using std::enable_if_t;
#include "hash.h"
#include "collections.h"

/* EDuke32's swap() takes pointers */
template <typename T> static inline void swap(T *const a, T *const b)
{
    T const t = *a;
    *a = *b;
    *b = t;
}

/* EDuke32's Fix16 (fix16.hpp): a 16.16 value the game adds to and
 * subtracts from (gamevars.h's Q16 pointers) */
struct Fix16 {
    fix16_t value;
    Fix16 &operator=(fix16_t v) { value = v; return *this; }
    Fix16 &operator+=(fix16_t v) { value += v; return *this; }
    Fix16 &operator-=(fix16_t v) { value -= v; return *this; }
    operator fix16_t() const { return value; }
};

/* EDuke32's picanm[] (a struct a tile) over JFBuild's packed bits: num 0-5,
 * the animation type 6-7 (EDuke32's sf & PICANM_ANIMTYPE_MASK, the same
 * values: sf reads the low byte), xofs 8-15, yofs 16-23, speed 24-27 */
struct frank_picanm_field {
    int &w;
    int shift, bits;
    bool sign;
    operator int() const
    {
        int const v = (w >> shift) & ((1 << bits) - 1);
        return sign && (v & (1 << (bits - 1))) ? v - (1 << bits) : v;
    }
    frank_picanm_field &operator=(int v)
    {
        int const m = ((1 << bits) - 1) << shift;
        w = (w & ~m) | ((v << shift) & m);
        return *this;
    }
    frank_picanm_field &operator|=(int v) { return *this = (int)*this | v; }
    frank_picanm_field &operator=(const frank_picanm_field &o) { return *this = (int)o; }
};
struct frank_picanm_ref {
    int &w;
    frank_picanm_field num, sf, xofs, yofs;
    frank_picanm_ref(int &word)
        : w(word), num{word, 0, 6, false}, sf{word, 0, 8, false}, xofs{word, 8, 8, true}, yofs{word, 16, 8, true}
    {
    }
};
struct frank_picanm_t {
    frank_picanm_ref operator[](int n) const { return frank_picanm_ref(picanm[n]); }
};
static const frank_picanm_t picanm_rr = {};
#define picanm picanm_rr
#ifndef PICANM_ANIMTYPE_MASK
#define PICANM_ANIMTYPE_NONE 0
#define PICANM_ANIMTYPE_OSC (1 << 6)
#define PICANM_ANIMTYPE_FWD (2 << 6)
#define PICANM_ANIMTYPE_BACK (3 << 6)
#define PICANM_ANIMTYPE_MASK (3 << 6)
#endif
/* fullbright pixels: the classic renderer has none to turn off */
#define PICANM_NOFULLBRIGHT_BIT 0

/* ---- the rest of game.cpp's ---- */

/* the tile cache: JFBuild's allocache */
struct frank_cache_t {
    void allocateBlock(intptr_t *h, int32_t n, void *lock) const { allocache((void **)h, n, (unsigned char *)lock); }
};
static const frank_cache_t g_cache = {};

/* rotatesprite clipped to the view window */
static inline void rotatesprite_win(int32_t sx, int32_t sy, int32_t z, int16_t a, int16_t picnum, int8_t dashade,
                                    uint8_t dapalnum, int32_t dastat)
{
    rotatesprite(sx, sy, z, a, picnum, dashade, dapalnum, dastat, windowx1, windowy1, windowx2, windowy2);
}

/* EDuke32's typed print: its arguments one after another */
static inline void frank_print1(const char *s) { buildprintf("%s", s); }
static inline void frank_print1(char *s) { buildprintf("%s", s); }
template <typename T> static inline typename std::enable_if<std::is_integral<T>::value>::type frank_print1(T v)
{
    if (std::is_signed<T>::value) buildprintf("%lld", (long long)v); else buildprintf("%llu", (unsigned long long)v);
}
template <typename... Args> static inline void frank_buildprint(Args... args)
{
    int dummy[] = {0, (frank_print1(args), 0)...};
    (void)dummy;
}
#undef buildprint
#define buildprint frank_buildprint

static inline void realloc_copy(char **fn, const char *name)
{
    size_t const len = strlen(name) + 1;
    *fn = (char *)realloc(*fn, len);
    memcpy(*fn, name, len);
}
static inline char *Bstrtolower(char *str)
{
    for (char *p = str; p && *p; p++) *p = (char)tolower(*p);
    return str;
}

/* movies: no texture filtering in the classic renderer */
#define CUTSCENE_FORCEFILTER 1
#define CUTSCENE_FORCENOFILTER 2
#define CUTSCENE_TEXTUREFILTER 4

/* .def modules, mods, map hacks, per-map ART: not on the board */
extern GrowArray<char *> g_defModules;
extern char g_modDir[260];
typedef struct { uint8_t md4[16]; char *mhkfile, *title; } usermaphack_t;
extern usermaphack_t g_loadedMapHack;
#define artClearMapArt() ((void)0)
#define paletteFixTranslucencyMask() ((void)0)

/* the logs and the fatal errors */
#define LOG_F(verbosity, ...) (buildprintf(__VA_ARGS__), buildputs("\n"))
#define DLOG_F(verbosity, ...) ((void)0)
#define VLOG_F(verbosity, ...) LOG_F(verbosity, __VA_ARGS__)
void fatal_exit(const char *msg);
#define set_memerr_handler(fn) ((void)0)
/* the engine's behaviour: JFBuild's, as for Duke Nukem 3D (no switch) */
#define ENGINE_19961112 2
extern int32_t enginecompatibilitymode;

/* the frame rate limit: the board shows every frame it draws */
extern int32_t r_maxfps;
extern uint64_t g_frameDelay;
static inline uint64_t calcFrameDelay(int maxFPS) { (void)maxFPS; return 0; }
double timerGetFractionalTicks(void);

/* a tile in memory: EDuke32's tileLoad says whether it is */
static inline int frank_tileload(int16_t tile)
{
    loadtile(tile);
    return waloff[tile] != 0;
}
#undef tileLoad
#define tileLoad frank_tileload

/* EDuke32's engine: a wall seen from its front, a sprite copied for drawing */
static inline int32_t wallvisible(int32_t x, int32_t y, int16_t wallnum)
{
    walltype const *w1 = &wall[wallnum], *w2 = &wall[w1->point2];
    int32_t const a1 = getangle(w1->x - x, w1->y - y), a2 = getangle(w2->x - x, w2->y - y);
    return ((a2 + (2048 - a1)) & 2047) <= 1024;
}
static inline tspriteptr_t renderAddTSpriteFromSprite(uint16_t spritenum)
{
    tspriteptr_t const t = &tsprite[spritesortcnt++];
    *t = sprite[spritenum];
    t->owner = spritenum;
    return t;
}

/* ---- EDuke32's audiolib calls, on jfaudiolib ---- */
#define FX_ONESHOT 0
#define FX_LOOP 1
/* FX_Play: compat.h's (jfaudiolib's looped play, once with no loop start) */
/* FX_Play3D: jfaudiolib has no looped 3D sound: a looped one at full volume,
 * then placed with FX_Pan3D */
static inline int FX_Play3D(char *ptr, uint32_t len, int loophow, int pitch, int angle, int distance,
                            int priority, float volume, intptr_t callbackval)
{
    (void)volume;
    if (loophow == FX_LOOP) {
        int const h = FX_PlayLoopedAuto(ptr, len, 0, -1, pitch, 255, 255, 255, priority, callbackval);
        if (h > 0) FX_Pan3D(h, angle, distance);
        return h;
    }
    return FX_PlayAuto3D(ptr, len, pitch, angle, distance, priority, callbackval);
}

/* the Windows keys (EDuke32's scancodes.h) */
#ifndef sc_LeftWin
#define sc_LeftWin 0xdb
#define sc_RightWin 0xdc
#endif

/* the console (OSD): JFBuild's, set up as the board needs; EDuke32's extras
 * do nothing */
#define OSD_SetVersion(...) ((void)0)
#define OSD_PROTECTED 0
#define OSD_Exec(file) ((void)0)

/* no joystick axes (EDuke32's joystick state) */
typedef struct { int32_t numAxes, numButtons, numHats, isGameController; } frank_joystick_t;
static const frank_joystick_t joystick = {0, 0, 0, 0};
#define joyHasButton(b) 0
#define CONTROLLER_BUTTON_START 6
/* the game's OSD string function takes a const string */
#define OSD_SetFunctions(drawchar, drawstr, drawcursor, colwidth, rowheight, clearbg, gettime, onshow) \
    OSD_SetFunctions((drawchar), (void (*)(int, int, char *, int, int, int))(drawstr), (drawcursor), (colwidth), \
                     (rowheight), (clearbg), (gettime), (onshow))
/* EDuke32's adds the error colours and a protection flag */
#define OSD_SetParameters(promptshade, promptpal, editshade, editpal, textshade, textpal, ...) \
    OSD_SetParameters((promptshade), (promptpal), (editshade), (editpal), (textshade), (textpal))

/* ---- menus.cpp's ---- */
#ifndef ROTATESPRITE_FULL16
#define ROTATESPRITE_FULL16 2048 /* the game's: the coordinates are 16.16 (screentext.cpp) */
#endif
#ifndef RS_ALIGN_L
#define RS_ALIGN_L 256 /* widescreen alignment: the board is 4:3 */
#define RS_ALIGN_R 512
#define RS_ALIGN_MASK (RS_ALIGN_L | RS_ALIGN_R)
#define RS_STRETCH 1024
#endif
#ifndef NUMKEYS
#define NUMKEYS 256
#endif

/* the menus' mouse: no pointer on the board */
enum { MOUSE_IDLE = 0, MOUSE_PRESSED, MOUSE_HELD, MOUSE_RELEASED };
extern int32_t g_mouseClickState;
extern vec2_t g_mouseAbs;
enum class LastSeenInput { Keyboard, Mouse, Joystick };
extern LastSeenInput CONTROL_LastSeenInput;
#define mouseAdvanceClickState() 0
#define mouseReadAbs(pos, abs) 0
extern float CONTROL_MouseSensitivity;
#define CONTROL_FreeMouseBind(i) ((void)0)
/* jfmact's axis mappings take the device: the joystick's */
#define CONTROL_MapAnalogAxis(whichaxis, whichanalog) CONTROL_MapAnalogAxis((whichaxis), (whichanalog), controldevice_joystick)
#define CONTROL_MapDigitalAxis(whichaxis, whichfunction, direction) \
    CONTROL_MapDigitalAxis((whichaxis), (whichfunction), (direction), controldevice_joystick)
/* the key names (EDuke32's keyboard.h), filled from jfmact's at the start */
extern char const *g_keyNameTable[NUMKEYS];
#ifndef Bisdigit
#define Bisdigit isdigit
#endif
extern int32_t FX_MixRate;
extern float CONTROL_MouseAxesSensitivity[2];
#define CONTROL_SetAnalogAxisInvert(axis, invert) ((void)0)

/* the video options: one mode, no vsync choice, no colour correction */
extern int32_t r_borderless, vsync, nogl;
extern "C" int gammabrightness;
extern float g_videoSaturation, g_videoContrast;
#define videoSetVsync(v) (v)
#define DEFAULT_SATURATION 1.f
#define DEFAULT_CONTRAST 1.f
#define MIN_SATURATION 0.f
#define MAX_SATURATION 4.f
#define MIN_CONTRAST 0.1f
#define MAX_CONTRAST 3.f
#define MIN_GAMMA 0.1f
#define MAX_GAMMA 4.f
extern int32_t numalphatabs;

/* the music devices: the board's OPL; no SoundFont */
#define ASS_OPL3 9
#define ASS_SF2 10
extern char SF2_BankFile[260];
extern int32_t AL_Stereo;

/* a darker screen behind the menus: every pixel through the palette's
 * shade table (EDuke32 draws a translucent black rectangle) */
void videoFadeToBlack(int32_t moreopaque);

/* the hash EDuke32 keys some caches with (savegame thumbnails): FNV-1a */
static inline uint32_t XXH32(const void *data, size_t len, uint32_t seed)
{
    uint8_t const *p = (uint8_t const *)data;
    uint32_t h = 2166136261u ^ seed;
    while (len--) h = (h ^ *p++) * 16777619u;
    return h;
}

typedef struct { int32_t unused; } droidinput_t;

/* ---- player.cpp's ---- */

/* the mouse as EDuke32's mact scales it (mact/src/control.cpp): jfmact
 * gives the raw delta in mousex/mousey (FRANK_REDNECK) */
#ifndef DEFAULTMOUSESENSITIVITY
#define DEFAULTMOUSESENSITIVITY (25.f)
#endif
#define DEFAULTMOUSEUNIT (.031337f)
static inline void frank_control_getinput(ControlInfo *info)
{
    CONTROL_GetInput(info);
    float const fx = info->mousex * DEFAULTMOUSEUNIT * CONTROL_MouseSensitivity * CONTROL_MouseAxesSensitivity[0];
    float const fy = info->mousey * DEFAULTMOUSEUNIT * CONTROL_MouseSensitivity * CONTROL_MouseAxesSensitivity[1];
    info->mousex = (int32_t)lrintf(fx < -0x1ffff ? -0x1ffff : fx > 0x1ffff ? 0x1ffff : fx);
    info->mousey = (int32_t)lrintf(fy < -0x1ffff ? -0x1ffff : fy > 0x1ffff ? 0x1ffff : fy);
}
#define CONTROL_GetInput frank_control_getinput

/* EDuke32's fix16 arithmetic (libfixmath's, on int64) */
#ifndef fix16_mul
static inline fix16_t fix16_mul(fix16_t a, fix16_t b) { return (fix16_t)(((int64_t)a * b) >> 16); }
static inline fix16_t fix16_div(fix16_t a, fix16_t b) { return b ? (fix16_t)(((int64_t)a << 16) / b) : 0; }
#endif
#ifndef fix16_to_float
static inline float fix16_to_float(fix16_t a) { return (float)a * (1.f / 65536.f); }
static inline fix16_t fix16_from_float(float a) { return (fix16_t)(a * 65536.f); }
#endif
#ifndef fPI
#define fPI 3.14159265358979323846f
#endif
static inline uint32_t uhypsq(int32_t dx, int32_t dy) { return (uint32_t)dx * dx + (uint32_t)dy * dy; }
static inline int32_t logapproach(int32_t val, int32_t targetval)
{
    int32_t const dif = targetval - val;
    return (dif >> 1) ? val + (dif >> 1) : targetval;
}
static inline int32_t redwallp(walltype const *wal) { return wal->nextwall >= 0 && wal->nextsector >= 0; }

/* the collision calls with a vec3_t (EDuke32's), on JFBuild's */
static inline int32_t clipmove(vec3_t *pos, int16_t *sectnum, int32_t xvect, int32_t yvect, int32_t walldist,
                               int32_t ceildist, int32_t flordist, uint32_t cliptype)
{
    return clipmove(&pos->x, &pos->y, &pos->z, sectnum, xvect, yvect, walldist, ceildist, flordist, cliptype);
}
static inline int32_t pushmove(vec3_t *pos, int16_t *sectnum, int32_t walldist, int32_t ceildist, int32_t flordist,
                               uint32_t cliptype)
{
    return pushmove(&pos->x, &pos->y, &pos->z, sectnum, walldist, ceildist, flordist, cliptype);
}
static inline void getzrange(const vec3_t *pos, int16_t sectnum, int32_t *ceilz, int32_t *ceilhit, int32_t *florz,
                             int32_t *florhit, int32_t walldist, uint32_t cliptype)
{
    getzrange(pos->x, pos->y, pos->z, sectnum, ceilz, ceilhit, florz, florhit, walldist, cliptype);
}

/* EDuke32 names for JFBuild calls (actors, sectors, demos, config) */
typedef intptr_t native_t;
static inline uint32_t B_UNBUF32(const void *p) { uint32_t v; memcpy(&v, p, 4); return B_LITTLE32(v); }
static inline uint16_t B_UNBUF16(const void *p) { uint16_t v; memcpy(&v, p, 2); return B_LITTLE16(v); }
static inline void B_BUF32(void *p, uint32_t v) { v = B_LITTLE32(v); memcpy(p, &v, 4); }
static inline void B_BUF16(void *p, uint16_t v) { v = B_LITTLE16(v); memcpy(p, &v, 2); }
#define kdfread_LZ4 kdfread
#define dfwrite_LZ4 dfwrite
#define renderFlushPerms flushperms
#define KB_SetLastScanCode(sc) ((void)0) /* KB_GetLastScanCode() takes the key already */
static inline void dragpoint(int16_t point, int32_t x, int32_t y, uint8_t UNUSED(flags)) { dragpoint(point, x, y); }
static inline void rotatepoint(vec2_t const pivot, vec2_t p, int16_t daang, vec2_t *p2)
{
    rotatepoint(pivot.x, pivot.y, p.x, p.y, daang, &p2->x, &p2->y);
}
static inline int32_t clipinsidebox(vec2_t const pos, int16_t wallnum, int32_t walldist)
{
    return clipinsidebox(pos.x, pos.y, wallnum, walldist);
}
/* the blacklist callbacks the game passes all return 0 */
static inline void neartag(int32_t xs, int32_t ys, int32_t zs, int16_t sectnum, int16_t ange, int16_t *sect,
                           int16_t *wal, int16_t *spr, int32_t *dist, int32_t range, uint8_t tagsearch,
                           int32_t (*blacklist)(int32_t))
{
    (void)blacklist;
    neartag(xs, ys, zs, sectnum, ange, sect, wal, spr, dist, range, tagsearch);
}
#include "scriplib.h"
static inline int SCRIPT_GetString(int32 h, const char *sec, const char *entry, char *dest)
{
    return SCRIPT_GetString(h, sec, entry, dest, 260); /* the game's buffers are BMAX_PATH or more */
}

/* EDuke32's lookup tables: 8-bit fog colours (JFBuild's are 6-bit), a NULL
   remap is the identity, and g_noFloorPal */
static inline void paletteMakeLookupTable(int32_t palnum, const void *remapbuf, uint8_t r, uint8_t g, uint8_t b,
                                          char noFloorPal)
{
    static unsigned char idmap[256];
    if ((unsigned)palnum >= MAXPALOOKUPS)
        return;
    g_noFloorPal[palnum] = noFloorPal;
    if (remapbuf == NULL)
    {
        if ((r | g | b) == 0)
        {
            palookup[palnum] = palookup[0];
            return;
        }
        for (int i = 0; i < 256; i++)
            idmap[i] = i;
        remapbuf = idmap;
    }
    makepalookup(palnum, (unsigned char *)remapbuf, r >> 2, g >> 2, b >> 2, 1);
}

/* EDuke32's tileCopySection: a rectangle of one tile onto another, 255 clear */
void tileCopySection(int32_t tilenume1, int32_t sx1, int32_t sy1, int32_t xsiz, int32_t ysiz, int32_t tilenume2,
                     int32_t sx2, int32_t sy2);

#define NEGATE_ON_CONDITION(value, condition) (((value) ^ -(!!(condition))) + !!(condition))
#ifndef clamp2
#define clamp2(in, min, max) ((in) <= (min) ? (min) : ((in) >= (max) ? (max) : (in)))
#endif
#define YAX_CEILING 0
#define YAX_FLOOR 1
static inline void rotatevec(vec2_t const p, int16_t daang, vec2_t *p2)
{
    rotatepoint(0, 0, p.x, p.y, daang, &p2->x, &p2->y);
}
#define E_SpriteIsValid(i) ((unsigned)(i) < MAXSPRITES && sprite[i].statnum != MAXSTATUS)
#define kread_and_test(handle, buffer, leng) (kread((handle), (buffer), (leng)) != (int32_t)(leng))
static inline int32_t paletteLoadLookupTable(int32_t fp)
{
    uint8_t numlookups, palnum;
    char remapbuf[256];
    if (kread_and_test(fp, &numlookups, 1))
        return -1;
    for (int j = 0; j < numlookups; j++)
    {
        if (kread_and_test(fp, &palnum, 1) || kread_and_test(fp, remapbuf, 256))
            return -1;
        paletteMakeLookupTable(palnum, remapbuf, 0, 0, 0, 0);
    }
    return 0;
}
#define removesearchpaths_withuser(usermask) ((void)0) /* the board keeps one game */
#define handleevents_peekkeys() 0
#define yax_getneighborsect(x, y, sectnum, cf) (-1)

#define ROTATESPRITE_MAX 16384 /* the game's: the status bar's scaling (screentext.cpp) */
#ifndef RS_CENTERORIGIN
#define RS_CENTERORIGIN (1 << 30) /* the split screen's: never on the board */
#endif
#define MAXBASEPALS FRANK_BASEPALS
#ifndef CACHE1D_LOCKED
#define CACHE1D_UNLOCKED 199
#define CACHE1D_LOCKED 200
#endif

/* EDuke32's fade: 8-bit colours and amount; JFBuild's are 6-bit */
static inline void videoFadePalette(uint8_t r, uint8_t g, uint8_t b, uint8_t offset)
{
    setpalettefade(r >> 2, g >> 2, b >> 2, offset >> 2);
}

/* the overhead map's colours: EDuke32's editor palette (16 VGA colours,
   then grey shades), matched to the game palette once it is loaded */
uint8_t *frank_editorcolors(void);
#define editorcolors (frank_editorcolors())
#define redcol (frank_editorcolors()[12])

static inline void fix16_to_str(fix16_t v, char *buf, int decimals)
{
    sprintf(buf, "%.*f", decimals, v / 65536.0);
}

static inline int32_t engineLoadBoard(const char *filename, char flags, vec3_t *dapos, int16_t *daang,
                                      int16_t *dacursectnum)
{
    return loadboard((char *)filename, flags, &dapos->x, &dapos->y, &dapos->z, daang, dacursectnum);
}
#define engineLoadMHK(filename) (-1) /* no map hacks: they adjust the GL renderers' sprites */
#define usermaphacks ((usermaphack_t *)NULL)
#define num_usermaphacks 0
static inline int compare_usermaphacks(const void *, const void *) { return 0; }
static inline void append_ext_UNSAFE(char *outbuf, const char *ext)
{
    char *p = strrchr(outbuf, '.');
    if (!p || strchr(p, '/'))
        p = outbuf + strlen(outbuf);
    strcpy(p, ext);
}
extern char apptitle[256];
#ifndef Bfseek
#define Bfseek fseek
#endif

/* EDuke32's numbered save files: the first free saveNNNN name */
struct OutputFileCounter
{
    uint16_t count = 0;
    FILE *opennextfile(char *fn, char *zeros)
    {
        FILE *file;
        do
        {
            if (count > 9999)
                return nullptr;
            unsigned a = count++;
            zeros[0] = '0' + (a / 1000) % 10;
            zeros[1] = '0' + (a / 100) % 10;
            zeros[2] = '0' + (a / 10) % 10;
            zeros[3] = '0' + a % 10;
        } while ((file = fopen(fn, "rb")) != nullptr && (fclose(file), 1));
        return fopen(fn, "wb");
    }
};
#define artSetupMapArt(filename) ((void)0) /* no per-map art */
#define calc_sector_reachability() ((void)0) /* for EDuke32's sprite culling */
#define debug_break() ((void)0)
#ifndef Bisupper
#define Bisupper isupper
#define Bislower islower
#endif

/* EDuke32's menu input (b_advance, b_return, b_escape, dir) over jfmact's
   UserInput (button0: Enter/Space, left mouse, pad A; button1: Escape,
   right mouse, pad B) */
#define dir_Up dir_North
#define dir_Down dir_South
#define dir_Left dir_West
#define dir_Right dir_East
#define M_LEFTBUTTON LEFT_MOUSE
#define M_WHEELUP WHEELUP_MOUSE
#define M_WHEELDOWN WHEELDOWN_MOUSE
typedef struct { int32_t b_advance, b_return, b_escape; direction dir; } frank_userinput_t;
frank_userinput_t *frank_getuserinput(void);
void frank_clearuserinput(void);
#define CONTROL_GetUserInput(info) frank_getuserinput()
#define CONTROL_ClearUserInput(info) frank_clearuserinput()
void CONTROL_ClearAllButtons(void);

/* EDuke32's audiolib calls on jfaudiolib */
static inline int FX_Init(int numvoices, int numchannels, int mixrate, void *initdata)
{
    int nc = numchannels, bits = 16, rate = mixrate;
    return FX_Init(ASS_AutoDetect, numvoices, &nc, &bits, &rate, initdata);
}
#include "music.h"
static inline int MUSIC_Init(int SoundCard) { return MUSIC_Init(SoundCard, ""); }
#define AL_RegisterTimbreBank MUSIC_RegisterTimbreBank
#define FX_PauseVoice FX_PauseSound
#define FX_GetPosition(voice, pos) ((void)0)
#define FX_SetPosition(voice, pos) ((void)0)
/* Duke 64's sounds (never on the board): no demand-feed voices */
#define FX_StartDemandFeedPlayback3D(...) (-1)
static inline int FX_StartDemandFeedPlayback(void (*)(const char **, uint32_t *, void *), int, int, int, int, int, int,
                                             int, int, int, intptr_t, void *)
{
    return -1;
}

/* the CD music: Redneck Rampage's tracks 2-10 as files, played by the
   platform (MUSIC/TrackNN.wav) */
extern "C" {
int frank_cd_play(int track);
void frank_cd_stop(void);
void frank_cd_pause(int paused);
int frank_cd_active(void);
void frank_cd_volume(int volume);
}
#define NEG_ALPHA_TO_BLEND(alpha, blend, orientation) do { \
    if ((alpha) < 0) { (blend) = -(alpha); (alpha) = 0; (orientation) |= 1; } \
} while (0)
#ifndef Bsscanf
#define Bsscanf sscanf
#endif
extern int32_t g_controllerSupportFlags, g_rotatespriteNoWidescreen;
#define CONTROLLER_DISABLED 1
struct hex { uint32_t v; hex(uint32_t x) : v(x) {} };
static inline void frank_print1(hex h) { buildprintf("%x", h.v); }
#ifdef __cplusplus
extern "C" int frank_numgroupfiles(void);
#else
int frank_numgroupfiles(void);
#endif
#define numgroupfiles frank_numgroupfiles()
#define krename(crcval, filenum, newname) ((void)0) /* one 1.5 GRP's renamed files: not Redneck's */
#define OSD_GetShadePal(ch, shadeptr, palptr) ((void)0)
#define CLEARLINES2D(starty, dy, col) ((void)0)
/* the movie player's lock with the mixer: the board's mixer runs at a safe point */
typedef int mutex_t;
#define mutex_init(m) ((void)0)
#define mutex_destroy(m) ((void)0)
#define mutex_lock(m) ((void)0)
#define mutex_unlock(m) ((void)0)

/* EDuke32's Bcrc32 chains (zlib's crc32): the GRP is checksummed in 8 MB
   pieces; NBlood-Amiga's took one piece only */
#undef Bcrc32
uint32_t frank_crc32(const void *data, size_t length, uint32_t crc);
#define Bcrc32(data, length, crc) frank_crc32((data), (length), (crc))

/* frank-redneck: on the board an allocation that fails is an error screen
   (fatal_exit), not a fault on a NULL pointer */
#ifdef FRANK_BOARD
void *frank_xmalloc(size_t n);
void *frank_xcalloc(size_t n, size_t m);
void *frank_xrealloc(void *p, size_t n);
#undef Xmalloc
#undef Xcalloc
#undef Xrealloc
#define Xmalloc frank_xmalloc
#define Xcalloc frank_xcalloc
#define Xrealloc frank_xrealloc
#endif

/* frank-redneck: game code the profile shows every frame runs from SRAM */
#ifdef FRANK_BOARD
#define FRANK_HOT __attribute__((section(".time_critical.rr"), noinline))
#else
#define FRANK_HOT
#endif
