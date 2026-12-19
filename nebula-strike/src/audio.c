#include "audio.h"
#include "gba.h"
#include "gen/music.h"

#define LEN(units)      ((64 - (units)) & 0x3F)
#define DUTY(d)         ((d) << 6)
#define ENV(vol, dir, step) (((vol) << 12) | ((dir) << 11) | ((step) << 8))
#define HZ(f)           (2048 - 131072 / (f))
#define TRIG(f)         ((f) | (1 << 14) | (1 << 15))
#define SWEEP(shift, dir, time) ((shift) | ((dir) << 3) | ((time) << 4))
#define NOISE(ratio, width, shift) ((ratio) | ((width) << 3) | ((shift) << 4))

static int current_track = -1;
static int graze_cool = 0;

void audio_init(void)
{
    REG_SOUNDCNT_X = 0x80;
    REG_SOUNDCNT_L = 0xFF77;
    REG_SOUNDCNT_H = 0x0002;
    REG_SOUNDBIAS = 0x0200;
    current_track = -1;
}

static void music_play(const s8* data, int len)
{
    REG_TM0CNT_H = 0;
    REG_DMA1CNT_H = 0;
    REG_SOUNDCNT_H = 0x0002 | (1 << 2) | (1 << 8) | (1 << 9) | (1 << 11);
    REG_SOUNDCNT_H = 0x0002 | (1 << 2) | (1 << 8) | (1 << 9);
    REG_TM0CNT_L = 65536 - 1024;
    REG_DMA1SAD = (u32)data;
    REG_DMA1DAD = 0x040000A0;
    REG_DMA1CNT_L = len / 4;
    REG_DMA1CNT_H = DMA_ENABLE | DMA_32BIT | DMA_REPEAT | DMA_DST_FIX | DMA_AT_FIFO;
    REG_TM0CNT_H = 0x80;
}

void audio_music_start(int track)
{
    if (track == current_track)
        return;
    current_track = track;
    if (track == 0)
        music_play(music_stage, MUSIC_STAGE_LEN);
    else
        music_play(music_boss, MUSIC_BOSS_LEN);
}

void audio_music_stop(void)
{
    current_track = -1;
    REG_TM0CNT_H = 0;
    REG_DMA1CNT_H = 0;
    REG_SOUNDCNT_H = 0x0002;
}

void sfx_shoot(void)
{
    REG_SOUND1CNT_L = SWEEP(2, 1, 2);
    REG_SOUND1CNT_H = LEN(12) | DUTY(1) | ENV(8, 1, 1);
    REG_SOUND1CNT_X = TRIG(HZ(1900));
}

void sfx_hit(void)
{
    REG_SOUND2CNT_L = LEN(3) | DUTY(2) | ENV(4, 1, 1);
    REG_SOUND2CNT_H = TRIG(HZ(1200));
}

void sfx_explode(void)
{
    REG_SOUND4CNT_L = LEN(26) | ENV(13, 1, 1);
    REG_SOUND4CNT_H = TRIG(NOISE(3, 0, 5));
}

void sfx_big_explode(void)
{
    REG_SOUND4CNT_L = LEN(60) | ENV(15, 1, 1);
    REG_SOUND4CNT_H = TRIG(NOISE(2, 0, 3));
    REG_SOUND1CNT_L = SWEEP(2, 1, 3);
    REG_SOUND1CNT_H = LEN(40) | DUTY(2) | ENV(12, 1, 2);
    REG_SOUND1CNT_X = TRIG(HZ(170));
}

void sfx_pickup(void)
{
    REG_SOUND1CNT_L = SWEEP(1, 0, 3);
    REG_SOUND1CNT_H = LEN(18) | DUTY(1) | ENV(10, 0, 1);
    REG_SOUND1CNT_X = TRIG(HZ(720));
}

void sfx_bomb(void)
{
    REG_SOUND4CNT_L = LEN(60) | ENV(15, 1, 1);
    REG_SOUND4CNT_H = TRIG(NOISE(1, 0, 2));
    REG_SOUND1CNT_L = SWEEP(2, 1, 4);
    REG_SOUND1CNT_H = LEN(56) | DUTY(2) | ENV(14, 1, 1);
    REG_SOUND1CNT_X = TRIG(HZ(520));
}

void sfx_death(void)
{
    REG_SOUND1CNT_L = SWEEP(1, 1, 4);
    REG_SOUND1CNT_H = LEN(50) | DUTY(2) | ENV(13, 1, 1);
    REG_SOUND1CNT_X = TRIG(HZ(680));
}

void sfx_warning(void)
{
    REG_SOUND2CNT_L = LEN(40) | DUTY(2) | ENV(11, 0, 0);
    REG_SOUND2CNT_H = TRIG(HZ(620));
}

void sfx_graze(void)
{
    if (graze_cool)
        return;
    graze_cool = 3;
    REG_SOUND2CNT_L = LEN(2) | DUTY(0) | ENV(3, 0, 0);
    REG_SOUND2CNT_H = TRIG(HZ(2600));
}

void audio_update(void)
{
    if (graze_cool)
        graze_cool--;
}
