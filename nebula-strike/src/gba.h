#ifndef GBA_H
#define GBA_H

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef volatile u16 vu16;
typedef volatile u32 vu32;

#define REG_BASE 0x04000000
#define REG_DISPCNT   (*(vu16*)(REG_BASE + 0x000))
#define REG_DISPSTAT  (*(vu16*)(REG_BASE + 0x004))
#define REG_VCOUNT    (*(vu16*)(REG_BASE + 0x006))
#define REG_BG0CNT    (*(vu16*)(REG_BASE + 0x008))
#define REG_BG1CNT    (*(vu16*)(REG_BASE + 0x00A))
#define REG_BG2CNT    (*(vu16*)(REG_BASE + 0x00C))
#define REG_BG3CNT    (*(vu16*)(REG_BASE + 0x00E))
#define REG_BG0HOFS   (*(vu16*)(REG_BASE + 0x010))
#define REG_BG0VOFS   (*(vu16*)(REG_BASE + 0x012))
#define REG_BG1HOFS   (*(vu16*)(REG_BASE + 0x014))
#define REG_BG1VOFS   (*(vu16*)(REG_BASE + 0x016))
#define REG_BG2HOFS   (*(vu16*)(REG_BASE + 0x018))
#define REG_BG2VOFS   (*(vu16*)(REG_BASE + 0x01A))
#define REG_BG3HOFS   (*(vu16*)(REG_BASE + 0x01C))
#define REG_BG3VOFS   (*(vu16*)(REG_BASE + 0x01E))
#define REG_BLDCNT    (*(vu16*)(REG_BASE + 0x050))
#define REG_BLDALPHA  (*(vu16*)(REG_BASE + 0x052))
#define REG_BLDY      (*(vu16*)(REG_BASE + 0x054))
#define REG_SOUND1CNT_L (*(vu16*)(REG_BASE + 0x060))
#define REG_SOUND1CNT_H (*(vu16*)(REG_BASE + 0x062))
#define REG_SOUND1CNT_X (*(vu16*)(REG_BASE + 0x064))
#define REG_SOUND2CNT_L (*(vu16*)(REG_BASE + 0x068))
#define REG_SOUND2CNT_H (*(vu16*)(REG_BASE + 0x06C))
#define REG_SOUND3CNT_L (*(vu16*)(REG_BASE + 0x070))
#define REG_SOUND3CNT_H (*(vu16*)(REG_BASE + 0x072))
#define REG_SOUND3CNT_X (*(vu16*)(REG_BASE + 0x074))
#define REG_SOUND4CNT_L (*(vu16*)(REG_BASE + 0x078))
#define REG_SOUND4CNT_H (*(vu16*)(REG_BASE + 0x07C))
#define REG_SOUNDCNT_L  (*(vu16*)(REG_BASE + 0x080))
#define REG_SOUNDCNT_H  (*(vu16*)(REG_BASE + 0x082))
#define REG_SOUNDCNT_X  (*(vu16*)(REG_BASE + 0x084))
#define REG_SOUNDBIAS   (*(vu16*)(REG_BASE + 0x088))
#define REG_WAVE_RAM    ((vu16*)(REG_BASE + 0x090))
#define REG_FIFO_A      (*(vu32*)(REG_BASE + 0x0A0))
#define REG_FIFO_B      (*(vu32*)(REG_BASE + 0x0A4))
#define REG_DMA1SAD     (*(vu32*)(REG_BASE + 0x0BC))
#define REG_DMA1DAD     (*(vu32*)(REG_BASE + 0x0C0))
#define REG_DMA1CNT_L   (*(vu16*)(REG_BASE + 0x0C4))
#define REG_DMA1CNT_H   (*(vu16*)(REG_BASE + 0x0C6))
#define REG_DMA3SAD     (*(vu32*)(REG_BASE + 0x0D4))
#define REG_DMA3DAD     (*(vu32*)(REG_BASE + 0x0D8))
#define REG_DMA3CNT_L   (*(vu16*)(REG_BASE + 0x0DC))
#define REG_DMA3CNT_H   (*(vu16*)(REG_BASE + 0x0DE))
#define REG_TM0CNT_L    (*(vu16*)(REG_BASE + 0x100))
#define REG_TM2CNT_L    (*(vu16*)(REG_BASE + 0x108))
#define REG_TM2CNT_H    (*(vu16*)(REG_BASE + 0x10A))
#define REG_TM0CNT_H    (*(vu16*)(REG_BASE + 0x102))
#define REG_KEYINPUT    (*(vu16*)(REG_BASE + 0x130))
#define REG_IE          (*(vu16*)(REG_BASE + 0x200))
#define REG_IF          (*(vu16*)(REG_BASE + 0x202))
#define REG_IME         (*(vu16*)(REG_BASE + 0x208))

#define MEM_PALETTE  ((vu16*)0x05000000)
#define MEM_PAL_BG   ((vu16*)0x05000000)
#define MEM_PAL_OBJ  ((vu16*)0x05000200)
#define MEM_VRAM     ((vu16*)0x06000000)
#define MEM_VRAM32   ((vu32*)0x06000000)
#define MEM_OBJ_VRAM ((vu32*)0x06010000)
#define MEM_OAM      ((vu16*)0x07000000)

#define DISPCNT_MODE0   0x0000
#define DISPCNT_OBJ_1D  0x0040
#define DISPCNT_BG0     0x0100
#define DISPCNT_BG1     0x0200
#define DISPCNT_BG2     0x0400
#define DISPCNT_BG3     0x0800
#define DISPCNT_OBJ     0x1000

#define KEY_A      0x0001
#define KEY_B      0x0002
#define KEY_SELECT 0x0004
#define KEY_START  0x0008
#define KEY_RIGHT  0x0010
#define KEY_LEFT   0x0020
#define KEY_UP     0x0040
#define KEY_DOWN   0x0080
#define KEY_R      0x0100
#define KEY_L      0x0200

#define RGB15(r, g, b) ((u16)((r) | ((g) << 5) | ((b) << 10)))

#define DMA_ENABLE  0x8000
#define DMA_32BIT   0x0400
#define DMA_16BIT   0x0000
#define DMA_REPEAT  0x0200
#define DMA_SRC_INC 0x0000
#define DMA_DST_INC 0x0000
#define DMA_DST_FIX 0x0040
#define DMA_AT_VBLANK 0x1000
#define DMA_AT_FIFO  0x3000
#define DMA_IRQ      0x4000

#define BG_PRIO(n)   (n)
#define BG_CHARBASE(n) ((n) << 2)
#define BG_SCREENBASE(n) ((n) << 8)
#define BG_4BPP      0x0000
#define BG_8BPP      0x0080
#define BG_SIZE_256x256 0x0000
#define BG_SIZE_512x256 0x4000
#define BG_SIZE_256x512 0x8000
#define BG_SIZE_512x512 0xC000

#define OBJ_SHAPE_SQUARE 0x0000
#define OBJ_SHAPE_WIDE   0x4000
#define OBJ_SHAPE_TALL   0x8000
#define OBJ_MODE_NORMAL  0x0000
#define OBJ_MODE_BLEND   0x0400
#define OBJ_MODE_OBJWIN  0x0800
#define OBJ_AFFINE       0x0100
#define OBJ_DISABLE      0x0200
#define OBJ_DOUBLE_SIZE  0x0200

typedef struct {
    u16 attr0;
    u16 attr1;
    u16 attr2;
    s16 fill;
} OAMEntry;

extern volatile u32 g_frame;

static inline u16 keys_down(void) { return (u16)(~REG_KEYINPUT & 0x03FF); }

#endif
