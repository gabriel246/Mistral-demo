#ifndef GAME_H
#define GAME_H

#include "gba.h"

enum {
    STATE_TITLE = 0,
    STATE_STAGE = 1,
    STATE_CLEAR = 2,
    STATE_GAMEOVER = 3,
};

void game_init(void);
void game_update(void);

extern volatile u32 g_dbg[20];

#endif
