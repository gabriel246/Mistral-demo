#ifndef VIDEO_H
#define VIDEO_H

#include "gba.h"

#define BG_MAP(sb)   ((u16*)(0x06000000 + (sb) * 0x800))
#define BG_TILES(cb) ((u32*)(0x06000000 + (cb) * 0x4000))

#define SB_NEB  24
#define SB_STAR 26
#define SB_DUST 27
#define SB_HUD  28

#define PAL_TEXT_WHITE  3
#define PAL_TEXT_YELLOW 4
#define PAL_TEXT_CYAN   5
#define PAL_TEXT_RED    6
#define PAL_TEXT_GREEN  7
#define PAL_TEXT_GRAY   8
#define PAL_LOGO        9

void video_init(void);
void video_flush(void);
void video_scroll(int bg, int x_fixed, int y_fixed);

void spr_reset(void);
int spr_add(int x, int y, int w, int h, int tile, int pal, int prio, int hflip, int vflip);
int spr_add_mode(int x, int y, int w, int h, int tile, int pal, int prio, int mode);
int spr_add_affine(int x, int y, int w, int h, int tile, int pal, int prio, int mat, int double_size, int mode);
void spr_affine_set(int mat, int pa, int pb, int pc, int pd);
void spr_affine_rotscale(int mat, int angle, int scale);
int spr_used(void);

void text_clear(void);
void text_tile(int x, int y, int tile, int pal);
void text_put(int x, int y, const char* s, int pal);
void text_putn(int x, int y, u32 value, int digits, int pal);
void logo_draw(int x, int y);
void logo_clear(void);

void fade_white(int amount);
void fade_black(int amount);
void fade_off(void);
void blend_shield(int on);

extern const s16 sin_table[256];

static inline int fsin(int angle) { return sin_table[angle & 255]; }
static inline int fcos(int angle) { return sin_table[(angle + 64) & 255]; }

#endif
