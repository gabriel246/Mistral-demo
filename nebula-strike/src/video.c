#include "video.h"
#include "gen/assets.h"

static OAMEntry shadow[128];
static int spr_n;
static int scroll_x[4];
static int scroll_y[4];

static void copy32(volatile void* dst, const void* src, int words)
{
    volatile u32* d = (volatile u32*)dst;
    const u32* s = (const u32*)src;
    for (int i = 0; i < words; i++)
        d[i] = s[i];
}

static void fill16(volatile void* dst, u16 value, int count)
{
    volatile u16* d = (volatile u16*)dst;
    for (int i = 0; i < count; i++)
        d[i] = value;
}

void video_init(void)
{
    REG_IME = 0;
    REG_DISPCNT = 0;

    copy32(MEM_PAL_BG, bg_palette, 256 * 2 / 4);
    copy32(MEM_PAL_OBJ, obj_palette, 256 * 2 / 4);
    MEM_PAL_BG[0] = RGB15(1, 1, 6);

    copy32(BG_TILES(0), star_tiles, STAR_TILE_COUNT * 8);
    copy32((u8*)BG_TILES(0) + STAR_TILE_COUNT * 32, dust_tiles, DUST_TILE_COUNT * 8);
    copy32(BG_TILES(1), neb_tiles, NEB_TILE_COUNT * 8);
    copy32(BG_TILES(2), font_tiles, FONT_TILE_COUNT * 8);
    copy32((u8*)BG_TILES(2) + FONT_TILE_COUNT * 32, logo_tiles, LOGO_TILE_COUNT * 8);
    copy32(MEM_OBJ_VRAM, obj_tiles, OBJ_TILE_COUNT * 8);

    copy32(BG_MAP(SB_NEB), neb_map, NEB_MAP_W * NEB_MAP_H / 2);
    copy32(BG_MAP(SB_STAR), star_map, 32 * 32 / 2);
    copy32(BG_MAP(SB_DUST), dust_map, 32 * 32 / 2);
    fill16(BG_MAP(SB_HUD), 0, 32 * 32);

    REG_BG0CNT = BG_PRIO(3) | BG_CHARBASE(1) | BG_SCREENBASE(SB_NEB) | BG_4BPP |
        (NEB_MAP_W == 64 ? BG_SIZE_512x256 : BG_SIZE_256x256);
    REG_BG1CNT = BG_PRIO(3) | BG_CHARBASE(0) | BG_SCREENBASE(SB_STAR) | BG_4BPP | BG_SIZE_256x256;
    REG_BG2CNT = BG_PRIO(2) | BG_CHARBASE(0) | BG_SCREENBASE(SB_DUST) | BG_4BPP | BG_SIZE_256x256;
    REG_BG3CNT = BG_PRIO(0) | BG_CHARBASE(2) | BG_SCREENBASE(SB_HUD) | BG_4BPP | BG_SIZE_256x256;

    for (int i = 0; i < 4; i++) {
        scroll_x[i] = 0;
        scroll_y[i] = 0;
    }
    spr_reset();
    video_flush();

    REG_DISPCNT = DISPCNT_MODE0 | DISPCNT_OBJ_1D | DISPCNT_BG0 | DISPCNT_BG1 |
        DISPCNT_BG2 | DISPCNT_BG3 | DISPCNT_OBJ;
    REG_DISPSTAT = (1 << 3);
    REG_IME = 1;
}

void video_scroll(int bg, int x_fixed, int y_fixed)
{
    scroll_x[bg] = x_fixed;
    scroll_y[bg] = y_fixed;
}

void video_flush(void)
{
    REG_BG0HOFS = (scroll_x[0] >> 8) & 0x1FF;
    REG_BG0VOFS = (scroll_y[0] >> 8) & 0x1FF;
    REG_BG1HOFS = (scroll_x[1] >> 8) & 0x1FF;
    REG_BG1VOFS = (scroll_y[1] >> 8) & 0x1FF;
    REG_BG2HOFS = (scroll_x[2] >> 8) & 0x1FF;
    REG_BG2VOFS = (scroll_y[2] >> 8) & 0x1FF;
    REG_BG3HOFS = (scroll_x[3] >> 8) & 0x1FF;
    REG_BG3VOFS = (scroll_y[3] >> 8) & 0x1FF;

    REG_DMA3CNT_H = 0;
    REG_DMA3SAD = (u32)shadow;
    REG_DMA3DAD = 0x07000000;
    REG_DMA3CNT_L = 128 * 2;
    REG_DMA3CNT_H = DMA_ENABLE | DMA_32BIT;
}

static int size_bits(int w, int h, int* shape)
{
    if (w == h) {
        *shape = OBJ_SHAPE_SQUARE;
        if (w == 8) return 0;
        if (w == 16) return 1;
        if (w == 32) return 2;
        if (w == 64) return 3;
    } else if (w > h) {
        *shape = OBJ_SHAPE_WIDE;
        if (w == 16 && h == 8) return 0;
        if (w == 32 && h == 8) return 1;
        if (w == 32 && h == 16) return 2;
        if (w == 64 && h == 32) return 3;
    } else {
        *shape = OBJ_SHAPE_TALL;
        if (w == 8 && h == 16) return 0;
        if (w == 8 && h == 32) return 1;
        if (w == 16 && h == 32) return 2;
        if (w == 32 && h == 64) return 3;
    }
    return -1;
}

void spr_reset(void)
{
    for (int i = 0; i < 128; i++) {
        shadow[i].attr0 = OBJ_DISABLE;
        shadow[i].attr1 = 0;
        shadow[i].attr2 = 0;
    }
    spr_n = 0;
}

int spr_used(void)
{
    return spr_n;
}

static int spr_alloc(void)
{
    if (spr_n >= 128)
        return -1;
    return spr_n++;
}

int spr_add_mode(int x, int y, int w, int h, int tile, int pal, int prio, int mode)
{
    int shape;
    int size = size_bits(w, h, &shape);
    int i = spr_alloc();
    if (i < 0 || size < 0)
        return -1;
    shadow[i].attr0 = (y & 0xFF) | shape | mode;
    shadow[i].attr1 = (x & 0x1FF) | (size << 14);
    shadow[i].attr2 = (tile & 0x3FF) | (prio << 10) | (pal << 12);
    return i;
}

int spr_add(int x, int y, int w, int h, int tile, int pal, int prio, int hflip, int vflip)
{
    int i = spr_add_mode(x, y, w, h, tile, pal, prio, OBJ_MODE_NORMAL);
    if (i >= 0) {
        shadow[i].attr1 |= (hflip ? (1 << 12) : 0) | (vflip ? (1 << 13) : 0);
    }
    return i;
}

int spr_add_affine(int x, int y, int w, int h, int tile, int pal, int prio, int mat,
    int double_size, int mode)
{
    int shape;
    int size = size_bits(w, h, &shape);
    int i = spr_alloc();
    if (i < 0 || size < 0)
        return -1;
    shadow[i].attr0 = (y & 0xFF) | shape | OBJ_AFFINE | (double_size ? OBJ_DOUBLE_SIZE : 0) | mode;
    shadow[i].attr1 = (x & 0x1FF) | ((mat & 31) << 9) | (size << 14);
    shadow[i].attr2 = (tile & 0x3FF) | (prio << 10) | (pal << 12);
    return i;
}

void spr_affine_set(int mat, int pa, int pb, int pc, int pd)
{
    int base = (mat & 31) * 4;
    shadow[base + 0].fill = pa;
    shadow[base + 1].fill = pb;
    shadow[base + 2].fill = pc;
    shadow[base + 3].fill = pd;
}

void spr_affine_rotscale(int mat, int angle, int scale)
{
    int s = (fsin(angle) * scale) >> 8;
    int c = (fcos(angle) * scale) >> 8;
    spr_affine_set(mat, c, -s, s, c);
}

void text_clear(void)
{
    fill16(BG_MAP(SB_HUD), 0, 32 * 32);
}

void text_tile(int x, int y, int tile, int pal)
{
    if (x < 0 || x >= 32 || y < 0 || y >= 32)
        return;
    BG_MAP(SB_HUD)[y * 32 + x] = (tile & 0x3FF) | (pal << 12);
}

void text_put(int x, int y, const char* s, int pal)
{
    while (*s) {
        char c = *s++;
        if (c >= 32 && c <= 126)
            text_tile(x++, y, FONT_TILE_BASE + (c - 32), pal);
        else
            x++;
    }
}

void text_putn(int x, int y, u32 value, int digits, int pal)
{
    static const u32 pow10[10] = {
        1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000
    };
    if (digits > 10)
        digits = 10;
    for (int i = digits - 1; i >= 0; i--) {
        u32 p = pow10[i];
        u32 d = 0;
        while (value >= p) {
            value -= p;
            d++;
        }
        text_tile(x + (digits - 1 - i), y, FONT_TILE_BASE + ('0' + d - 32), pal);
    }
}

void logo_draw(int x, int y)
{
    for (int ty = 0; ty < LOGO_MAP_H; ty++) {
        for (int tx = 0; tx < LOGO_MAP_W; tx++) {
            int px = x + tx;
            int py = y + ty;
            if (px < 0 || px >= 32 || py < 0 || py >= 32)
                continue;
            u16 e = logo_map[ty * LOGO_MAP_W + tx];
            BG_MAP(SB_HUD)[py * 32 + px] = (e & 0x0FFF) | (PAL_LOGO << 12);
        }
    }
}

void logo_clear(void)
{
    for (int ty = 0; ty < LOGO_MAP_H; ty++)
        for (int tx = 0; tx < LOGO_MAP_W; tx++)
            text_tile(tx, 1 + ty, 0, 0);
}

void fade_white(int amount)
{
    REG_BLDCNT = 0x3F | (2 << 6);
    REG_BLDY = amount > 16 ? 16 : amount;
}

void fade_black(int amount)
{
    REG_BLDCNT = 0x3F | (3 << 6);
    REG_BLDY = amount > 16 ? 16 : amount;
}

void fade_off(void)
{
    REG_BLDCNT = 0;
    REG_BLDY = 0;
}

void blend_shield(int on)
{
    if (on) {
        REG_BLDCNT = (1 << 4) | (1 << 6) | (1 << 8) | (1 << 9) | (1 << 10) | (1 << 13);
        REG_BLDALPHA = 10 | (6 << 8);
    } else {
        REG_BLDCNT = 0;
        REG_BLDALPHA = 0;
    }
}
