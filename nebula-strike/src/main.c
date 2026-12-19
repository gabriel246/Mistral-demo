#include "gba.h"
#include "video.h"
#include "audio.h"
#include "game.h"

volatile u32 g_frame;

static inline void wait_vblank(void)
{
    u32 f = g_frame;
    while (g_frame == f) {
    }
}

int main(void)
{
    video_init();
    audio_init();
    game_init();

    for (;;) {
        wait_vblank();
        game_update();
        audio_update();
        video_flush();
    }
    return 0;
}
