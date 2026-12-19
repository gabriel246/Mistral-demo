#ifndef GEN_ASSETS_H
#define GEN_ASSETS_H

#include "../gba.h"

#define NEB_TILE_COUNT 489
#define NEB_MAP_W 32
#define NEB_MAP_H 32
#define STAR_TILE_COUNT 146
#define DUST_TILE_BASE 146
#define DUST_TILE_COUNT 64
#define FONT_FIRST_CHAR 32
#define FONT_LAST_CHAR 126
#define FONT_TILE_BASE 0
#define FONT_ICON_LIFE 95
#define FONT_ICON_BOMB 96
#define FONT_ICON_GRAZE 97
#define FONT_BAR_FULL 98
#define FONT_BAR_HALF 99
#define FONT_BAR_EMPTY 100
#define FONT_ICON_CURSOR 101
#define FONT_ICON_DIAMOND 102
#define FONT_TILE_COUNT 103
#define LOGO_TILE_BASE 103
#define LOGO_TILE_COUNT 138
#define LOGO_MAP_W 30
#define LOGO_MAP_H 12
#define SPR_PLAYER_0_0_TILE 0
#define SPR_PLAYER_0_0_W 32
#define SPR_PLAYER_0_0_H 32
#define SPR_PLAYER_0_1_TILE 16
#define SPR_PLAYER_0_1_W 32
#define SPR_PLAYER_0_1_H 32
#define SPR_PLAYER_1_0_TILE 32
#define SPR_PLAYER_1_0_W 32
#define SPR_PLAYER_1_0_H 32
#define SPR_PLAYER_1_1_TILE 48
#define SPR_PLAYER_1_1_W 32
#define SPR_PLAYER_1_1_H 32
#define SPR_PLAYER_2_0_TILE 64
#define SPR_PLAYER_2_0_W 32
#define SPR_PLAYER_2_0_H 32
#define SPR_PLAYER_2_1_TILE 80
#define SPR_PLAYER_2_1_W 32
#define SPR_PLAYER_2_1_H 32
#define SPR_PBOLT_0_TILE 96
#define SPR_PBOLT_0_W 8
#define SPR_PBOLT_0_H 16
#define SPR_PBOLT_1_TILE 98
#define SPR_PBOLT_1_W 8
#define SPR_PBOLT_1_H 16
#define SPR_ORB_8_TILE 100
#define SPR_ORB_8_W 8
#define SPR_ORB_8_H 8
#define SPR_ORB_16_TILE 101
#define SPR_ORB_16_W 16
#define SPR_ORB_16_H 16
#define SPR_DRONE_TILE 105
#define SPR_DRONE_W 16
#define SPR_DRONE_H 16
#define SPR_TURRET_0_TILE 109
#define SPR_TURRET_0_W 16
#define SPR_TURRET_0_H 16
#define SPR_TURRET_1_TILE 113
#define SPR_TURRET_1_W 16
#define SPR_TURRET_1_H 16
#define SPR_DIVER_TILE 117
#define SPR_DIVER_W 16
#define SPR_DIVER_H 16
#define SPR_CARRIER_TILE 121
#define SPR_CARRIER_W 32
#define SPR_CARRIER_H 32
#define SPR_POWER_P_TILE 137
#define SPR_POWER_P_W 16
#define SPR_POWER_P_H 16
#define SPR_POWER_B_TILE 141
#define SPR_POWER_B_W 16
#define SPR_POWER_B_H 16
#define SPR_POWER_S_TILE 145
#define SPR_POWER_S_W 16
#define SPR_POWER_S_H 16
#define SPR_POWER_L_TILE 149
#define SPR_POWER_L_W 16
#define SPR_POWER_L_H 16
#define SPR_EXPL_S_0_TILE 153
#define SPR_EXPL_S_0_W 16
#define SPR_EXPL_S_0_H 16
#define SPR_EXPL_S_1_TILE 157
#define SPR_EXPL_S_1_W 16
#define SPR_EXPL_S_1_H 16
#define SPR_EXPL_S_2_TILE 161
#define SPR_EXPL_S_2_W 16
#define SPR_EXPL_S_2_H 16
#define SPR_EXPL_S_3_TILE 165
#define SPR_EXPL_S_3_W 16
#define SPR_EXPL_S_3_H 16
#define SPR_EXPL_S_4_TILE 169
#define SPR_EXPL_S_4_W 16
#define SPR_EXPL_S_4_H 16
#define SPR_EXPL_S_5_TILE 173
#define SPR_EXPL_S_5_W 16
#define SPR_EXPL_S_5_H 16
#define SPR_EXPL_B_0_TILE 177
#define SPR_EXPL_B_0_W 32
#define SPR_EXPL_B_0_H 32
#define SPR_EXPL_B_1_TILE 193
#define SPR_EXPL_B_1_W 32
#define SPR_EXPL_B_1_H 32
#define SPR_EXPL_B_2_TILE 209
#define SPR_EXPL_B_2_W 32
#define SPR_EXPL_B_2_H 32
#define SPR_EXPL_B_3_TILE 225
#define SPR_EXPL_B_3_W 32
#define SPR_EXPL_B_3_H 32
#define SPR_EXPL_B_4_TILE 241
#define SPR_EXPL_B_4_W 32
#define SPR_EXPL_B_4_H 32
#define SPR_BOSS_RING_TILE 257
#define SPR_BOSS_RING_W 64
#define SPR_BOSS_RING_H 64
#define SPR_BOSS_CORE_TILE 321
#define SPR_BOSS_CORE_W 64
#define SPR_BOSS_CORE_H 64
#define SPR_SHIELD_TILE 385
#define SPR_SHIELD_W 64
#define SPR_SHIELD_H 64
#define OBJ_TILE_COUNT 449

extern const u16 bg_palette[];
extern const u16 obj_palette[];
extern const u32 neb_tiles[];
extern const u16 neb_map[];
extern const u32 star_tiles[];
extern const u16 star_map[];
extern const u32 dust_tiles[];
extern const u16 dust_map[];
extern const u32 font_tiles[];
extern const u32 logo_tiles[];
extern const u16 logo_map[];
extern const u32 obj_tiles[];
extern const s16 sin_table[];

#endif
