#include "game.h"
#include "video.h"
#include "audio.h"
#include "gen/assets.h"

#define MAX_ENEMIES  16
#define MAX_EBULLETS 64
#define MAX_PBULLETS 16
#define MAX_EXPL     12
#define MAX_POW      6

#define BOLT_SPEED   (5 << 8)
#define PLAYER_SPEED (400)
#define PLAYER_SPEED_FOCUS (190)

volatile u32 g_dbg[20];
static u32 cpu_cycles;

enum { ET_DRONE, ET_DIVER, ET_TURRET, ET_CARRIER };
enum { POW_P, POW_B, POW_S, POW_L };

typedef struct {
    u8 alive, type, hp, maxhp, flash, drop;
    s32 x, y, vx, vy, x0;
    s16 amp;
    u16 t, fire, param;
} Enemy;

typedef struct {
    u8 alive, pal, big, grazed;
    s32 x, y, vx, vy;
    u16 t;
} EBullet;

typedef struct {
    u8 alive, dmg;
    s32 x, y, vx, vy;
} PBullet;

typedef struct {
    u8 alive, big;
    s32 x, y;
    u16 age;
} Explosion;

typedef struct {
    u8 alive, type;
    s32 x, y;
    u16 t;
} Powerup;

typedef struct {
    s32 x, y;
    u32 score;
    u8 lives, bombs, power;
    u8 mult, chain;
    u16 chain_timer;
    u16 fire_timer, invuln, respawn;
    u16 graze, graze_prog;
    u8 bomb_timer;
    u8 bank;
} Player;

typedef struct {
    u8 state, paused;
    u8 loop;
    u16 stage_time;
    u16 script_idx;
    u8 boss_state;
    u16 boss_timer;
    u16 clear_timer;
    u16 over_timer;
    u16 title_timer;
    u8 fade;
    u8 fade_dir;
    s8 shake_x, shake_y;
    u16 shake;
    u32 hi;
} Game;

typedef struct {
    u8 active;
    s32 x, y;
    u16 t;
    s16 hp, maxhp;
    s16 pod_hp[2], pod_maxhp;
    u8 phase;
    u16 fire1, fire2, fire3;
    s16 angle;
    u8 flash;
} Boss;

typedef struct {
    u16 frame;
    u8 type;
    u8 x;
    u8 param;
} SpawnEvent;

static Player player;
static Game game;
static Boss boss;
static Enemy enemies[MAX_ENEMIES];
static EBullet ebullets[MAX_EBULLETS];
static PBullet pbullets[MAX_PBULLETS];
static Explosion expls[MAX_EXPL];
static Powerup pows[MAX_POW];

static u32 rng_state = 0x12345678;
static u16 prev_keys;
static u16 g_keys_pressed;
static int scroll_neb_x, scroll_neb_y, scroll_star_y, scroll_dust_y;

static u32 rnd(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 isqrt(u32 x)
{
    u32 res = 0;
    u32 bit = 1u << 30;
    while (bit > x)
        bit >>= 2;
    while (bit) {
        if (x >= res + bit) {
            x -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return res;
}

static void aim_vec(s32 x, s32 y, s32 speed, s32* vx, s32* vy)
{
    s32 dx = (s32)(player.x >> 8) - (s32)(x >> 8);
    s32 dy = (s32)(player.y >> 8) - (s32)(y >> 8);
    u32 len = isqrt((u32)(dx * dx + dy * dy));
    if (len == 0)
        len = 1;
    *vx = (speed * dx) / (s32)len;
    *vy = (speed * dy) / (s32)len;
}

static void rotate_vec(s32* vx, s32* vy, int angle)
{
    s32 c = fcos(angle);
    s32 s = fsin(angle);
    s32 x = *vx;
    s32 y = *vy;
    *vx = (x * c - y * s) >> 8;
    *vy = (x * s + y * c) >> 8;
}

static s32 diff_speed(s32 speed)
{
    return (speed * (256 + game.loop * 26)) >> 8;
}

static int diff_rate(int base)
{
    int r = base - game.loop * 9;
    return r < 28 ? 28 : r;
}

/* ------------------------------------------------------------------ script */
static const SpawnEvent script[] = {
    { 40, ET_DRONE, 40, 0 }, { 48, ET_DRONE, 80, 0 }, { 56, ET_DRONE, 120, 0 },
    { 64, ET_DRONE, 160, 0 }, { 72, ET_DRONE, 200, 0 },
    { 110, ET_DRONE, 200, 1 }, { 118, ET_DRONE, 160, 1 }, { 126, ET_DRONE, 120, 1 },
    { 134, ET_DRONE, 80, 1 }, { 142, ET_DRONE, 40, 1 },
    { 260, ET_DIVER, 60, 0 }, { 276, ET_DIVER, 180, 0 }, { 292, ET_DIVER, 120, 0 },
    { 250, ET_DRONE, 30, 2 }, { 258, ET_DRONE, 70, 2 }, { 266, ET_DRONE, 110, 2 },
    { 274, ET_DRONE, 150, 2 }, { 282, ET_DRONE, 190, 2 }, { 290, ET_DRONE, 225, 2 },
    { 330, ET_TURRET, 55, 46 }, { 360, ET_TURRET, 185, 58 },
    { 400, ET_DRONE, 60, 1 }, { 408, ET_DRONE, 120, 1 }, { 416, ET_DRONE, 180, 1 },
    { 450, ET_CARRIER, 120, 0 },
    { 520, ET_DIVER, 40, 0 }, { 532, ET_DIVER, 200, 0 }, { 544, ET_DIVER, 90, 0 },
    { 556, ET_DIVER, 150, 0 }, { 568, ET_DIVER, 120, 0 },
    { 600, ET_TURRET, 40, 40 }, { 615, ET_TURRET, 200, 40 },
    { 650, ET_DRONE, 200, 2 }, { 658, ET_DRONE, 160, 2 }, { 666, ET_DRONE, 120, 2 },
    { 674, ET_DRONE, 80, 2 }, { 682, ET_DRONE, 40, 2 },
    { 720, ET_CARRIER, 80, 0 },
    { 760, ET_TURRET, 190, 62 },
    { 800, ET_DIVER, 60, 0 }, { 810, ET_DIVER, 180, 0 }, { 820, ET_DIVER, 120, 0 },
    { 850, ET_DRONE, 40, 1 }, { 858, ET_DRONE, 90, 1 }, { 866, ET_DRONE, 140, 1 },
    { 874, ET_DRONE, 190, 1 },
    { 920, 0xFF, 0, 0 },
};
#define SCRIPT_LEN (sizeof(script) / sizeof(script[0]))
#define BOSS_TRIGGER 960

/* ------------------------------------------------------------------ entities */
static void add_explosion(s32 x, s32 y, int big)
{
    for (int i = 0; i < MAX_EXPL; i++) {
        if (!expls[i].alive) {
            expls[i].alive = 1;
            expls[i].big = big;
            expls[i].x = x;
            expls[i].y = y;
            expls[i].age = 0;
            return;
        }
    }
}

static void add_ebullet(s32 x, s32 y, s32 vx, s32 vy, int pal, int big)
{
    for (int i = 0; i < MAX_EBULLETS; i++) {
        if (!ebullets[i].alive) {
            ebullets[i].alive = 1;
            ebullets[i].x = x;
            ebullets[i].y = y;
            ebullets[i].vx = vx;
            ebullets[i].vy = vy;
            ebullets[i].pal = pal;
            ebullets[i].big = big;
            ebullets[i].grazed = 0;
            ebullets[i].t = 0;
            return;
        }
    }
}

static void add_pbullet(s32 x, s32 y, s32 vx, s32 vy, int dmg)
{
    for (int i = 0; i < MAX_PBULLETS; i++) {
        if (!pbullets[i].alive) {
            pbullets[i].alive = 1;
            pbullets[i].x = x;
            pbullets[i].y = y;
            pbullets[i].vx = vx;
            pbullets[i].vy = vy;
            pbullets[i].dmg = dmg;
            return;
        }
    }
}

static void add_powerup(s32 x, s32 y, int type)
{
    for (int i = 0; i < MAX_POW; i++) {
        if (!pows[i].alive) {
            pows[i].alive = 1;
            pows[i].type = type;
            pows[i].x = x;
            pows[i].y = y;
            pows[i].t = 0;
            return;
        }
    }
}

static Enemy* add_enemy(int type, int x, int param)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].alive) {
            Enemy* e = &enemies[i];
            e->alive = 1;
            e->type = type;
            e->x = x << 8;
            e->x0 = x << 8;
            e->y = -(16 << 8);
            e->vx = 0;
            e->vy = 0;
            e->t = 0;
            e->fire = 40 + (rnd() & 31);
            e->flash = 0;
            e->param = param;
            e->drop = 0;
            switch (type) {
            case ET_DRONE:
                e->hp = e->maxhp = 1 + game.loop / 2;
                e->vy = diff_speed(270);
                e->amp = param == 0 ? 12 : (param == 1 ? 28 : 44);
                break;
            case ET_DIVER:
                e->hp = e->maxhp = 2 + game.loop / 2;
                e->vy = diff_speed(160);
                e->amp = 0;
                break;
            case ET_TURRET:
                e->hp = e->maxhp = 4 + game.loop;
                e->vy = diff_speed(200);
                e->amp = 0;
                break;
            case ET_CARRIER:
                e->hp = e->maxhp = 14 + game.loop * 4;
                e->vy = diff_speed(160);
                e->amp = 0;
                e->drop = 1;
                break;
            }
            return e;
        }
    }
    return (Enemy*)0;
}

static void enemy_kill(Enemy* e)
{
    u32 value = 100;
    int big = 0;
    switch (e->type) {
    case ET_DRONE: value = 100; break;
    case ET_DIVER: value = 150; break;
    case ET_TURRET: value = 300; break;
    case ET_CARRIER: value = 1000; big = 1; break;
    }
    e->alive = 0;
    add_explosion(e->x, e->y, big);
    if (big)
        sfx_big_explode();
    else
        sfx_explode();
    player.score += value * player.mult;
    player.chain++;
    player.chain_timer = 100;
    u8 m = 1 + player.chain / 3;
    player.mult = m > 8 ? 8 : m;
    if (e->drop) {
        add_powerup(e->x, e->y, POW_P);
    } else if ((rnd() & 0xFF) < (e->type == ET_TURRET ? 90 : 38)) {
        int r = rnd() & 3;
        add_powerup(e->x, e->y, r == 0 ? POW_P : (r == 1 ? POW_B : POW_S));
    }
}

/* ------------------------------------------------------------------ player */
static void player_fire(void)
{
    s32 px = player.x;
    s32 py = player.y - (14 << 8);
    s32 vx, vy;
    switch (player.power) {
    case 1:
        add_pbullet(px, py, 0, -BOLT_SPEED, 1);
        break;
    case 2:
        add_pbullet(px - (4 << 8), py, 0, -BOLT_SPEED, 1);
        add_pbullet(px + (4 << 8), py, 0, -BOLT_SPEED, 1);
        break;
    case 3:
        add_pbullet(px - (4 << 8), py, 0, -BOLT_SPEED, 1);
        add_pbullet(px + (4 << 8), py, 0, -BOLT_SPEED, 1);
        vx = 0; vy = -BOLT_SPEED; rotate_vec(&vx, &vy, -14);
        add_pbullet(px - (6 << 8), py, vx, vy, 1);
        vx = 0; vy = -BOLT_SPEED; rotate_vec(&vx, &vy, 14);
        add_pbullet(px + (6 << 8), py, vx, vy, 1);
        break;
    default:
        add_pbullet(px, py, 0, -BOLT_SPEED, 2);
        add_pbullet(px - (7 << 8), py + (2 << 8), 0, -BOLT_SPEED, 1);
        add_pbullet(px + (7 << 8), py + (2 << 8), 0, -BOLT_SPEED, 1);
        vx = 0; vy = -BOLT_SPEED; rotate_vec(&vx, &vy, -26);
        add_pbullet(px - (8 << 8), py + (4 << 8), vx, vy, 1);
        vx = 0; vy = -BOLT_SPEED; rotate_vec(&vx, &vy, 26);
        add_pbullet(px + (8 << 8), py + (4 << 8), vx, vy, 1);
        break;
    }
    sfx_shoot();
}

static void player_hit(void)
{
    if (player.invuln || player.respawn || player.bomb_timer)
        return;
    player.lives--;
    player.power = player.power > 1 ? player.power - 1 : 1;
    player.mult = 1;
    player.chain = 0;
    player.chain_timer = 0;
    add_explosion(player.x, player.y, 1);
    sfx_death();
    game.shake = 20;
    if (player.lives == 0) {
        game.state = STATE_GAMEOVER;
        game.over_timer = 0;
        if (player.score > game.hi)
            game.hi = player.score;
        audio_music_stop();
    } else {
        player.respawn = 80;
    }
}

static void player_bomb(void)
{
    if (player.bombs == 0 || player.bomb_timer || player.respawn)
        return;
    player.bombs--;
    player.bomb_timer = 90;
    sfx_bomb();
    game.shake = 30;
}

static void update_player(void)
{
    u16 keys = keys_down();
    int focus = (keys & KEY_L) != 0;
    int speed = focus ? PLAYER_SPEED_FOCUS : PLAYER_SPEED;
    s32 dx = 0, dy = 0;
    if (keys & KEY_LEFT) dx -= speed;
    if (keys & KEY_RIGHT) dx += speed;
    if (keys & KEY_UP) dy -= speed;
    if (keys & KEY_DOWN) dy += speed;
    if (dx && dy) {
        dx = (dx * 181) >> 8;
        dy = (dy * 181) >> 8;
    }
    player.bank = dx < 0 ? 1 : (dx > 0 ? 2 : 0);

    if (player.respawn) {
        player.respawn--;
        if (player.respawn == 0) {
            player.x = 120 << 8;
            player.y = 138 << 8;
            player.invuln = 140;
        }
    } else {
        player.x += dx;
        player.y += dy;
        if (player.x < (10 << 8)) player.x = 10 << 8;
        if (player.x > (230 << 8)) player.x = 230 << 8;
        if (player.y < (14 << 8)) player.y = 14 << 8;
        if (player.y > (144 << 8)) player.y = 144 << 8;

        if ((keys & KEY_A) && player.fire_timer == 0) {
            player_fire();
            player.fire_timer = player.power >= 4 ? 4 : (player.power == 1 ? 6 : 5);
        }
        if (g_keys_pressed & KEY_B)
            player_bomb();
    }
    if (player.fire_timer)
        player.fire_timer--;
    if (player.invuln)
        player.invuln--;

    if (player.bomb_timer) {
        player.bomb_timer--;
        for (int i = 0; i < MAX_EBULLETS; i++) {
            if (ebullets[i].alive) {
                ebullets[i].alive = 0;
                player.score += 5;
            }
        }
        if ((player.bomb_timer % 5) == 0) {
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].alive) {
                    enemies[i].hp--;
                    enemies[i].flash = 3;
                    if (enemies[i].hp == 0)
                        enemy_kill(&enemies[i]);
                }
            }
            if (boss.active && boss.phase >= 2 && boss.pod_hp[0] <= 0 && boss.pod_hp[1] <= 0) {
                boss.hp -= 2;
                boss.flash = 3;
            }
        }
        fade_white(player.bomb_timer / 6);
        if (player.bomb_timer == 0)
            fade_off();
    }

    if (player.chain_timer) {
        player.chain_timer--;
        if (player.chain_timer == 0) {
            player.chain = 0;
            player.mult = 1;
        }
    }
}

/* ------------------------------------------------------------------ enemies */
static void update_enemies(void)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy* e = &enemies[i];
        if (!e->alive)
            continue;
        e->t++;
        if (e->flash)
            e->flash--;
        switch (e->type) {
        case ET_DRONE:
            e->y += e->vy;
            e->x = e->x0 + ((fsin((int)e->t * 3 + e->param * 40) * e->amp) << 0);
            if (e->t > 50 && e->fire == 0 && (game.stage_time > 260 || game.loop > 0)) {
                s32 vx, vy;
                aim_vec(e->x, e->y, diff_speed(300), &vx, &vy);
                add_ebullet(e->x, e->y, vx, vy, 6, 0);
                e->fire = diff_rate(120);
            }
            break;
        case ET_DIVER:
            if (e->t < 36) {
                e->y += e->vy;
                if (e->y > (26 << 8))
                    e->vy = 0;
            } else if (e->t == 36) {
                aim_vec(e->x, e->y, diff_speed(470), &e->vx, &e->vy);
            } else {
                e->x += e->vx;
                e->y += e->vy;
            }
            break;
        case ET_TURRET: {
            s32 target = e->param << 8;
            if (e->t < 460) {
                if (e->y < target)
                    e->y += e->vy;
                else
                    e->vy = 0;
                e->x = e->x0 + (fsin((int)e->t * 2) * 10);
                if (e->y >= target - (1 << 8) && e->fire == 0) {
                    s32 vx, vy;
                    aim_vec(e->x, e->y, diff_speed(340), &vx, &vy);
                    for (int k = -1; k <= 1; k++) {
                        s32 rx = vx, ry = vy;
                        rotate_vec(&rx, &ry, k * 12);
                        add_ebullet(e->x, e->y + (8 << 8), rx, ry, 6, 0);
                    }
                    e->fire = diff_rate(80);
                }
            } else {
                e->y -= diff_speed(200);
            }
            break;
        }
        case ET_CARRIER:
            if (e->y < (46 << 8)) {
                e->y += e->vy;
            } else {
                e->vy = 0;
                e->x = e->x0 + (fsin((int)e->t) * 46);
                if (e->fire == 0) {
                    for (int k = 0; k < 10; k++) {
                        s32 vx = 0, vy = diff_speed(280);
                        rotate_vec(&vx, &vy, k * 26);
                        add_ebullet(e->x, e->y, vx, vy, 7, 0);
                    }
                    e->fire = diff_rate(130);
                }
                if ((e->t % 100) == 0 && e->t > 60) {
                    Enemy* d = add_enemy(ET_DRONE, (int)(e->x >> 8), 1);
                    if (d) {
                        d->x = e->x;
                        d->x0 = e->x;
                        d->y = e->y + (12 << 8);
                    }
                }
            }
            break;
        }
        if (e->fire)
            e->fire--;
        if (e->y > (176 << 8) || e->y < (-(40 << 8)) || e->x < (-(48 << 8)) || e->x > (288 << 8))
            e->alive = 0;
    }
}

/* ------------------------------------------------------------------ boss */
static void boss_start(void)
{
    boss.active = 1;
    boss.x = 120 << 8;
    boss.y = -(70 << 8);
    boss.t = 0;
    boss.maxhp = 100 + game.loop * 30;
    boss.hp = boss.maxhp;
    boss.pod_maxhp = 36 + game.loop * 10;
    boss.pod_hp[0] = boss.pod_maxhp;
    boss.pod_hp[1] = boss.pod_maxhp;
    boss.phase = 1;
    boss.fire1 = 90;
    boss.fire2 = 60;
    boss.fire3 = 150;
    boss.angle = 0;
    boss.flash = 0;
    game.boss_state = 2;
    game.boss_timer = 0;
    audio_music_stop();
    sfx_warning();
}

static s32 boss_pod_x(int idx)
{
    return boss.x + (idx == 0 ? -(52 << 8) : (52 << 8));
}

static s32 boss_pod_y(void)
{
    return boss.y + (10 << 8);
}

static void boss_fire(void)
{
    if (boss.phase == 1) {
        if (boss.fire1 == 0) {
            for (int k = 0; k < 16; k++) {
                s32 vx = 0, vy = diff_speed(300);
                rotate_vec(&vx, &vy, boss.angle + k * 16);
                add_ebullet(boss.x, boss.y, vx, vy, 7, 0);
            }
            boss.angle += 11;
            boss.fire1 = diff_rate(95);
        }
        if (boss.fire2 == 0) {
            int pod = (boss.t / 70) & 1;
            if (boss.pod_hp[pod] <= 0)
                pod ^= 1;
            if (boss.pod_hp[pod] > 0) {
                s32 vx, vy;
                aim_vec(boss_pod_x(pod), boss_pod_y(), diff_speed(360), &vx, &vy);
                for (int k = -1; k <= 1; k++) {
                    s32 rx = vx, ry = vy;
                    rotate_vec(&rx, &ry, k * 10);
                    add_ebullet(boss_pod_x(pod), boss_pod_y() + (10 << 8), rx, ry, 6, 0);
                }
            }
            boss.fire2 = diff_rate(75);
        }
    } else if (boss.phase == 2) {
        if (boss.fire1 == 0) {
            for (int arm = 0; arm < 2; arm++) {
                s32 vx = 0, vy = diff_speed(340);
                rotate_vec(&vx, &vy, boss.angle + arm * 128);
                add_ebullet(boss.x, boss.y, vx, vy, 8, 0);
            }
            boss.angle += 9;
            boss.fire1 = game.loop > 0 ? 5 : 7;
        }
        if (boss.fire2 == 0) {
            s32 vx, vy;
            aim_vec(boss.x, boss.y, diff_speed(420), &vx, &vy);
            for (int k = -2; k <= 2; k++) {
                s32 rx = vx, ry = vy;
                rotate_vec(&rx, &ry, k * 10);
                add_ebullet(boss.x, boss.y, rx, ry, 6, 0);
            }
            boss.fire2 = diff_rate(60);
        }
    } else {
        if (boss.fire1 == 0) {
            for (int arm = 0; arm < 3; arm++) {
                s32 vx = 0, vy = diff_speed(380);
                rotate_vec(&vx, &vy, boss.angle + arm * 85);
                add_ebullet(boss.x, boss.y, vx, vy, 8, 0);
            }
            boss.angle += 11;
            boss.fire1 = 5;
        }
        if (boss.fire2 == 0) {
            for (int k = 0; k < 16; k++) {
                s32 vx = 0, vy = diff_speed(320);
                rotate_vec(&vx, &vy, boss.angle + k * 16);
                add_ebullet(boss.x, boss.y, vx, vy, 7, 0);
            }
            s32 vx, vy;
            aim_vec(boss.x, boss.y, diff_speed(480), &vx, &vy);
            for (int k = -1; k <= 1; k++) {
                s32 rx = vx, ry = vy;
                rotate_vec(&rx, &ry, k * 8);
                add_ebullet(boss.x, boss.y, rx, ry, 6, 1);
            }
            boss.fire2 = diff_rate(50);
        }
        if (boss.fire3 == 0) {
            Enemy* d0 = add_enemy(ET_DRONE, (int)(boss.x >> 8) - 40, 1);
            Enemy* d1 = add_enemy(ET_DRONE, (int)(boss.x >> 8) + 40, 1);
            if (d0) { d0->x = boss.x - (40 << 8); d0->x0 = d0->x; d0->y = boss.y; }
            if (d1) { d1->x = boss.x + (40 << 8); d1->x0 = d1->x; d1->y = boss.y; }
            boss.fire3 = 170;
        }
    }
}

static void boss_die(void)
{
    boss.active = 0;
    game.boss_state = 4;
    game.boss_timer = 0;
    player.score += 20000 * player.mult;
    for (int i = 0; i < MAX_EBULLETS; i++)
        ebullets[i].alive = 0;
    sfx_big_explode();
    game.shake = 40;
    blend_shield(0);
}

static void update_boss(void)
{
    if (game.boss_state == 4) {
        game.boss_timer++;
        if ((game.boss_timer % 8) == 0) {
            s32 ex = boss.x + ((s32)(rnd() & 127) - 64) * 256;
            s32 ey = boss.y + ((s32)(rnd() & 63) - 32) * 256;
            add_explosion(ex, ey, 1);
            sfx_explode();
        }
        game.shake = 6;
        if (game.boss_timer > 150) {
            game.state = STATE_CLEAR;
            game.clear_timer = 0;
            audio_music_stop();
            u32 bonus = player.lives * 10000 + player.bombs * 5000 + player.graze * 10;
            player.score += bonus;
            if (player.score > game.hi)
                game.hi = player.score;
            fade_off();
        } else if (game.boss_timer > 120) {
            fade_white((game.boss_timer - 120) / 2);
        }
        return;
    }
    if (!boss.active)
        return;
    boss.t++;
    if (boss.flash)
        boss.flash--;

    if (game.boss_state == 2) {
        game.boss_timer++;
        boss.y += 300;
        if (boss.y >= (48 << 8)) {
            boss.y = 48 << 8;
            game.boss_state = 3;
            audio_music_start(1);
        }
        return;
    }
    if (boss.phase == 1) {
        boss.x = (120 << 8) + fsin((int)boss.t) * 40;
        boss.y = 48 << 8;
    } else if (boss.phase == 2) {
        boss.x = (120 << 8) + fsin((int)boss.t * 3 / 2) * 56;
        boss.y = (50 << 8) + fsin((int)boss.t * 7 / 10) * 14;
    } else {
        boss.x = (120 << 8) + fsin((int)boss.t * 2) * 64;
        boss.y = (46 << 8) + fsin((int)boss.t * 9 / 10) * 10;
        if ((boss.t & 31) == 0)
            game.shake = 3;
    }
    if (boss.x < (76 << 8)) boss.x = 76 << 8;
    if (boss.x > (164 << 8)) boss.x = 164 << 8;
    if (boss.y < (38 << 8)) boss.y = 38 << 8;
    if (boss.y > (62 << 8)) boss.y = 62 << 8;

    boss_fire();
    if (boss.fire1) boss.fire1--;
    if (boss.fire2) boss.fire2--;
    if (boss.fire3) boss.fire3--;

    if (boss.phase == 1 && boss.pod_hp[0] <= 0 && boss.pod_hp[1] <= 0) {
        boss.phase = 2;
        blend_shield(0);
        game.shake = 24;
        sfx_big_explode();
        add_explosion(boss_pod_x(0), boss_pod_y(), 1);
        add_explosion(boss_pod_x(1), boss_pod_y(), 1);
    }
    if (boss.phase == 2 && boss.hp <= boss.maxhp * 35 / 100) {
        boss.phase = 3;
        game.shake = 24;
        sfx_warning();
    }
    if (boss.hp <= 0)
        boss_die();
}

/* ------------------------------------------------------------------ collisions */
static int box_hit(s32 ax, s32 ay, int ahw, int ahh, s32 bx, s32 by, int bhw, int bhh)
{
    s32 dx = (ax - bx) >> 8;
    s32 dy = (ay - by) >> 8;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    return dx < (ahw + bhw) && dy < (ahh + bhh);
}

static void enemy_box(Enemy* e, int* hw, int* hh)
{
    switch (e->type) {
    case ET_DRONE: *hw = 6; *hh = 6; break;
    case ET_DIVER: *hw = 6; *hh = 6; break;
    case ET_TURRET: *hw = 7; *hh = 7; break;
    default: *hw = 14; *hh = 13; break;
    }
}

static void collisions(void)
{
    for (int i = 0; i < MAX_PBULLETS; i++) {
        PBullet* b = &pbullets[i];
        if (!b->alive)
            continue;
        for (int j = 0; j < MAX_ENEMIES; j++) {
            Enemy* e = &enemies[j];
            if (!e->alive)
                continue;
            int hw, hh;
            enemy_box(e, &hw, &hh);
            if (box_hit(b->x, b->y, 2, 5, e->x, e->y, hw, hh)) {
                b->alive = 0;
                e->hp -= b->dmg;
                e->flash = 4;
                sfx_hit();
                if (e->hp <= 0)
                    enemy_kill(e);
                break;
            }
        }
        if (!b->alive)
            continue;
        if (boss.active && game.boss_state == 3) {
            for (int p = 0; p < 2; p++) {
                if (boss.pod_hp[p] > 0 &&
                    box_hit(b->x, b->y, 2, 5, boss_pod_x(p), boss_pod_y(), 13, 13)) {
                    b->alive = 0;
                    boss.pod_hp[p] -= b->dmg;
                    boss.flash = 3;
                    sfx_hit();
                    if (boss.pod_hp[p] <= 0) {
                        boss.pod_hp[p] = 0;
                        player.score += 5000 * player.mult;
                        add_explosion(boss_pod_x(p), boss_pod_y(), 1);
                        sfx_big_explode();
                        game.shake = 18;
                    }
                    break;
                }
            }
            if (b->alive && boss.phase >= 2 &&
                box_hit(b->x, b->y, 2, 5, boss.x, boss.y, 19, 19)) {
                b->alive = 0;
                boss.hp -= b->dmg;
                boss.flash = 3;
                sfx_hit();
            } else if (b->alive && boss.phase == 1 &&
                box_hit(b->x, b->y, 2, 5, boss.x, boss.y, 19, 19)) {
                b->alive = 0;
                sfx_hit();
            }
        }
    }

    if (player.respawn || player.invuln || player.bomb_timer)
        return;

    for (int i = 0; i < MAX_EBULLETS; i++) {
        EBullet* b = &ebullets[i];
        if (!b->alive)
            continue;
        s32 dx = (b->x - player.x) >> 8;
        s32 dy = (b->y - player.y) >> 8;
        u32 d2 = (u32)(dx * dx + dy * dy);
        if (d2 < 12) {
            player_hit();
            return;
        }
        if (!b->grazed && d2 < 210) {
            b->grazed = 1;
            player.graze++;
            player.graze_prog++;
            player.score += 20 * player.mult;
            sfx_graze();
            if (player.graze_prog >= 40) {
                player.graze_prog = 0;
                if (player.bombs < 5) {
                    player.bombs++;
                    sfx_pickup();
                } else {
                    player.score += 2000;
                }
            }
        }
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy* e = &enemies[i];
        if (!e->alive)
            continue;
        int hw, hh;
        enemy_box(e, &hw, &hh);
        if (box_hit(player.x, player.y, 2, 2, e->x, e->y, hw, hh)) {
            player_hit();
            return;
        }
    }
    if (boss.active && game.boss_state == 3) {
        if (box_hit(player.x, player.y, 2, 2, boss.x, boss.y, 20, 20)) {
            player_hit();
            return;
        }
        for (int p = 0; p < 2; p++) {
            if (boss.pod_hp[p] > 0 &&
                box_hit(player.x, player.y, 2, 2, boss_pod_x(p), boss_pod_y(), 13, 13)) {
                player_hit();
                return;
            }
        }
    }
}

static void update_pickups(void)
{
    for (int i = 0; i < MAX_POW; i++) {
        Powerup* p = &pows[i];
        if (!p->alive)
            continue;
        p->t++;
        p->y += 150;
        p->x += fsin((int)p->t * 3) * 64;
        if (p->y > (168 << 8)) {
            p->alive = 0;
            continue;
        }
        if (!player.respawn && box_hit(p->x, p->y, 8, 8, player.x, player.y, 10, 10)) {
            p->alive = 0;
            sfx_pickup();
            switch (p->type) {
            case POW_P:
                if (player.power < 4)
                    player.power++;
                else
                    player.score += 1000;
                break;
            case POW_B:
                if (player.bombs < 5)
                    player.bombs++;
                else
                    player.score += 1000;
                break;
            case POW_S:
                player.score += 2000;
                break;
            case POW_L:
                if (player.lives < 5)
                    player.lives++;
                break;
            }
        }
    }
}

/* ------------------------------------------------------------------ drawing */
static int sx(int x) { return x + game.shake_x; }
static int sy(int y) { return y + game.shake_y; }

static void draw_sprite_centered(s32 x, s32 y, int w, int h, int tile, int pal, int flash)
{
    int px = (int)(x >> 8) - w / 2;
    int py = (int)(y >> 8) - h / 2;
    if (px < 0 || py < 0 || px >= 240 || py >= 160)
        return;
    spr_add(sx(px), sy(py), w, h, tile, flash ? 11 : pal, 1, 0, 0);
}

static void draw_world(void)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy* e = &enemies[i];
        if (!e->alive)
            continue;
        switch (e->type) {
        case ET_DRONE:
            draw_sprite_centered(e->x, e->y, 16, 16, SPR_DRONE_TILE, 2, e->flash);
            break;
        case ET_DIVER:
            draw_sprite_centered(e->x, e->y, 16, 16, SPR_DIVER_TILE, 4, e->flash);
            break;
        case ET_TURRET:
            draw_sprite_centered(e->x, e->y, 16, 16,
                (e->fire < 12) ? SPR_TURRET_1_TILE : SPR_TURRET_0_TILE, 3, e->flash);
            break;
        case ET_CARRIER:
            draw_sprite_centered(e->x, e->y, 32, 32, SPR_CARRIER_TILE, 5, e->flash);
            break;
        }
    }

    for (int i = 0; i < MAX_POW; i++) {
        Powerup* p = &pows[i];
        if (!p->alive)
            continue;
        int px = (int)(p->x >> 8) - 8;
        int py = (int)(p->y >> 8) - 8;
        if (px < 0 || py < 0 || px >= 240 || py >= 160)
            continue;
        int tile = SPR_POWER_P_TILE;
        if (p->type == POW_B) tile = SPR_POWER_B_TILE;
        if (p->type == POW_S) tile = SPR_POWER_S_TILE;
        if (p->type == POW_L) tile = SPR_POWER_L_TILE;
        int mat = 4 + i;
        spr_affine_set(mat, fcos((int)p->t * 6), 0, 0, 256);
        spr_add_affine(sx(px), sy(py), 16, 16, tile, 10, 1, mat, 0, OBJ_MODE_NORMAL);
    }

    for (int i = 0; i < MAX_PBULLETS; i++) {
        PBullet* b = &pbullets[i];
        if (!b->alive)
            continue;
        int px = (int)(b->x >> 8) - 4;
        int py = (int)(b->y >> 8) - 8;
        if (px < 0 || py < 0 || px >= 240 || py >= 160)
            continue;
        spr_add(sx(px), sy(py), 8, 16, SPR_PBOLT_0_TILE, 1, 1, 0, 0);
    }

    for (int i = 0; i < MAX_EBULLETS; i++) {
        EBullet* b = &ebullets[i];
        if (!b->alive)
            continue;
        int size = b->big ? 16 : 8;
        int px = (int)(b->x >> 8) - size / 2;
        int py = (int)(b->y >> 8) - size / 2;
        if (px < 0 || py < 0 || px >= 240 || py >= 160)
            continue;
        spr_add(sx(px), sy(py), size, size, b->big ? SPR_ORB_16_TILE : SPR_ORB_8_TILE,
            b->pal, 1, 0, 0);
    }

    for (int i = 0; i < MAX_EXPL; i++) {
        Explosion* ex = &expls[i];
        if (!ex->alive)
            continue;
        int frame, tile, size;
        if (ex->big) {
            frame = ex->age / 3;
            if (frame > 4) frame = 4;
            tile = SPR_EXPL_B_0_TILE + frame * 16;
            size = 32;
        } else {
            frame = ex->age / 2;
            if (frame > 5) frame = 5;
            tile = SPR_EXPL_S_0_TILE + frame * 4;
            size = 16;
        }
        int px = (int)(ex->x >> 8) - size / 2;
        int py = (int)(ex->y >> 8) - size / 2;
        if (px >= 0 && py >= 0 && px < 240 && py < 160)
            spr_add(sx(px), sy(py), size, size, tile, 9, 1, 0, 0);
    }

    if (boss.active) {
        int cx = (int)(boss.x >> 8);
        int cy = (int)(boss.y >> 8);
        for (int p = 0; p < 2; p++) {
            if (boss.pod_hp[p] > 0) {
                int px = (int)(boss_pod_x(p) >> 8) - 16;
                int py = (int)(boss_pod_y() >> 8) - 16;
                if (px >= 0 && py >= 0 && px < 240 && py < 160)
                    spr_add(sx(px), sy(py), 32, 32, SPR_CARRIER_TILE,
                        boss.flash ? 11 : 5, 1, p, 0);
            }
        }
        spr_affine_rotscale(0, (int)boss.t * 3, 256);
        spr_add_affine(sx(cx - 32), sy(cy - 32), 64, 64, SPR_BOSS_RING_TILE,
            boss.flash ? 11 : 12, 1, 0, 0, OBJ_MODE_NORMAL);
        int scale = 256 + fsin((int)boss.t * 8) * 20;
        spr_affine_rotscale(1, -(int)boss.t * 2, scale);
        spr_add_affine(sx(cx - 32), sy(cy - 32), 64, 64, SPR_BOSS_CORE_TILE,
            boss.flash ? 11 : 12, 1, 1, 0, OBJ_MODE_NORMAL);
        if (boss.phase == 1 && game.boss_state == 3) {
            spr_affine_rotscale(2, -(int)boss.t * 2, 256 + fsin((int)boss.t * 6) * 12);
            spr_add_affine(sx(cx - 32), sy(cy - 32), 64, 64, SPR_SHIELD_TILE, 13, 1, 2, 1,
                OBJ_MODE_BLEND);
            blend_shield(1);
        }
    }

    if (game.state == STATE_STAGE && !player.respawn) {
        int blink = player.invuln && ((g_frame >> 1) & 1);
        if (!blink) {
            int px = (int)(player.x >> 8) - 16;
            int py = (int)(player.y >> 8) - 16;
            int tile = SPR_PLAYER_0_0_TILE + player.bank * 32 + ((g_frame >> 2) & 1) * 16;
            spr_add(sx(px), sy(py), 32, 32, tile, 0, 1, 0, 0);
            if (keys_down() & KEY_L) {
                spr_add(sx((int)(player.x >> 8) - 4), sy((int)(player.y >> 8) - 4),
                    8, 8, SPR_ORB_8_TILE, 8, 1, 0, 0);
            }
        }
    }
}

static void update_explosions(void)
{
    for (int i = 0; i < MAX_EXPL; i++) {
        if (!expls[i].alive)
            continue;
        expls[i].age++;
        u16 max = expls[i].big ? 15 : 12;
        if (expls[i].age >= max)
            expls[i].alive = 0;
    }
}

static void update_bullets(void)
{
    for (int i = 0; i < MAX_PBULLETS; i++) {
        PBullet* b = &pbullets[i];
        if (!b->alive)
            continue;
        b->x += b->vx;
        b->y += b->vy;
        if (b->y < (-(16 << 8)) || b->x < (-(16 << 8)) || b->x > (256 << 8) || b->y > (176 << 8))
            b->alive = 0;
    }
    for (int i = 0; i < MAX_EBULLETS; i++) {
        EBullet* b = &ebullets[i];
        if (!b->alive)
            continue;
        b->x += b->vx;
        b->y += b->vy;
        b->t++;
        if (b->y < (-(24 << 8)) || b->y > (184 << 8) || b->x < (-(24 << 8)) || b->x > (264 << 8))
            b->alive = 0;
    }
}

/* ------------------------------------------------------------------ HUD */
static void draw_hud(void)
{
    text_clear();
    text_put(0, 0, "SCORE", PAL_TEXT_GRAY);
    text_putn(6, 0, player.score, 7, PAL_TEXT_WHITE);
    text_put(20, 0, "HI", PAL_TEXT_GRAY);
    text_putn(23, 0, game.hi, 7, PAL_TEXT_YELLOW);

    if (boss.active && game.boss_state >= 2) {
        text_put(0, 1, "CORE", PAL_TEXT_RED);
        int filled = boss.hp > 0 ? (boss.hp * 40) / boss.maxhp : 0;
        for (int i = 0; i < 20; i++) {
            int tile = FONT_BAR_EMPTY;
            if (i < filled / 2)
                tile = FONT_BAR_FULL;
            else if (i == filled / 2 && (filled & 1))
                tile = FONT_BAR_HALF;
            text_tile(5 + i, 1, tile, PAL_TEXT_RED);
        }
        for (int p = 0; p < 2; p++) {
            int x = 26 + p * 2;
            if (boss.pod_hp[p] > 0) {
                int f = (boss.pod_hp[p] * 2) / boss.pod_maxhp;
                for (int i = 0; i < 2; i++)
                    text_tile(x + i, 1, i < f ? FONT_BAR_FULL : FONT_BAR_EMPTY, PAL_TEXT_YELLOW);
            }
        }
    } else {
        text_put(0, 1, "STAGE", PAL_TEXT_GRAY);
        text_putn(6, 1, game.loop + 1, 2, PAL_TEXT_CYAN);
        if (player.mult > 1) {
            text_put(27, 1, "X", PAL_TEXT_YELLOW);
            text_putn(28, 1, player.mult, 1, PAL_TEXT_YELLOW);
        }
        text_put(20, 1, "CPU", PAL_TEXT_GRAY);
        text_putn(24, 1, cpu_cycles * 100 / 280896, 2,
            cpu_cycles > 200000 ? PAL_TEXT_RED : PAL_TEXT_GREEN);
    }

    for (int i = 0; i < player.lives; i++)
        text_tile(i, 19, FONT_ICON_LIFE, PAL_TEXT_CYAN);
    for (int i = 0; i < player.bombs; i++)
        text_tile(6 + i, 19, FONT_ICON_BOMB, PAL_TEXT_YELLOW);
    text_put(11, 19, "PWR", PAL_TEXT_GRAY);
    for (int i = 0; i < 4; i++)
        text_tile(15 + i, 19, i < player.power ? FONT_BAR_FULL : FONT_BAR_EMPTY, PAL_TEXT_GREEN);
    text_put(21, 19, "GR", PAL_TEXT_GRAY);
    text_putn(23, 19, player.graze, 3, PAL_TEXT_CYAN);
    if (player.mult > 1) {
        text_put(27, 19, "X", PAL_TEXT_YELLOW);
        text_putn(28, 19, player.mult, 1, PAL_TEXT_YELLOW);
    }
}

/* ------------------------------------------------------------------ states */
static void stage_init(void)
{
    for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].alive = 0;
    for (int i = 0; i < MAX_EBULLETS; i++) ebullets[i].alive = 0;
    for (int i = 0; i < MAX_PBULLETS; i++) pbullets[i].alive = 0;
    for (int i = 0; i < MAX_EXPL; i++) expls[i].alive = 0;
    for (int i = 0; i < MAX_POW; i++) pows[i].alive = 0;
    boss.active = 0;
    game.boss_state = 0;
    game.stage_time = 0;
    game.script_idx = 0;
    game.state = STATE_STAGE;
    game.paused = 0;
    player.x = 120 << 8;
    player.y = 138 << 8;
    player.invuln = 120;
    player.respawn = 0;
    player.bomb_timer = 0;
    player.fire_timer = 0;
    blend_shield(0);
    fade_off();
    audio_music_start(0);
}

static void new_game(void)
{
    player.score = 0;
    player.lives = 3;
    player.bombs = 2;
    player.power = 1;
    player.mult = 1;
    player.chain = 0;
    player.chain_timer = 0;
    player.graze = 0;
    player.graze_prog = 0;
    game.loop = 0;
    stage_init();
}

static void title_init(void)
{
    game.state = STATE_TITLE;
    game.title_timer = 0;
    boss.active = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].alive = 0;
    for (int i = 0; i < MAX_EBULLETS; i++) ebullets[i].alive = 0;
    for (int i = 0; i < MAX_PBULLETS; i++) pbullets[i].alive = 0;
    for (int i = 0; i < MAX_EXPL; i++) expls[i].alive = 0;
    for (int i = 0; i < MAX_POW; i++) pows[i].alive = 0;
    blend_shield(0);
    fade_off();
    audio_music_start(0);
}

void game_init(void)
{
    game.hi = 50000;
    game.loop = 0;
    game.shake = 0;
    game.shake_x = 0;
    game.shake_y = 0;
    player.score = 0;
    player.lives = 3;
    player.bombs = 2;
    player.power = 1;
    player.mult = 1;
    player.graze = 0;
    title_init();
}

static void update_scrolling(void)
{
    int dust_speed = 300;
    if (boss.active && boss.phase == 3)
        dust_speed = 620;
    scroll_neb_x += 5;
    scroll_neb_y += 26;
    scroll_star_y += 90;
    scroll_dust_y += dust_speed;
    video_scroll(0, scroll_neb_x & 0xFFFF, scroll_neb_y & 0xFFFF);
    video_scroll(1, 0, scroll_star_y & 0xFFFF);
    video_scroll(2, game.shake_x * 256, (scroll_dust_y & 0xFFFF) + game.shake_y * 256);
}

static void update_shake(void)
{
    if (game.shake) {
        game.shake--;
        game.shake_x = (s8)((rnd() & 3) - 2);
        game.shake_y = (s8)((rnd() & 3) - 2);
    } else {
        game.shake_x = 0;
        game.shake_y = 0;
    }
}

static void draw_title(void)
{
    text_clear();
    logo_draw(0, 1);
    text_put(9, 13, "GBA HARDWARE DEMO", PAL_TEXT_CYAN);
    if ((game.title_timer >> 5) & 1)
        text_put(10, 15, "PRESS START", PAL_TEXT_YELLOW);
    text_put(1, 17, "ARROWS MOVE  A FIRE  B BOMB", PAL_TEXT_GRAY);
    text_put(1, 18, "L FOCUS  -  GRAZE FOR BOMBS", PAL_TEXT_GRAY);
    text_put(19, 19, "HI", PAL_TEXT_GRAY);
    text_putn(22, 19, game.hi, 7, PAL_TEXT_YELLOW);
}

static void update_title(void)
{
    game.title_timer++;
    draw_title();
    if (g_keys_pressed & KEY_START) {
        new_game();
    }
}

static void update_stage(void)
{
    spr_reset();
    if (g_keys_pressed & KEY_START) {
        game.paused ^= 1;
    }
    if (game.paused) {
        draw_world();
        draw_hud();
        text_put(11, 9, "PAUSED", PAL_TEXT_YELLOW);
        return;
    }

    game.stage_time++;
    while (game.script_idx < SCRIPT_LEN && game.stage_time >= script[game.script_idx].frame) {
        if (script[game.script_idx].type != 0xFF)
            add_enemy(script[game.script_idx].type, script[game.script_idx].x,
                script[game.script_idx].param);
        game.script_idx++;
    }
    if (game.boss_state == 0 && game.stage_time > BOSS_TRIGGER) {
        game.boss_state = 1;
        game.boss_timer = 0;
        sfx_warning();
    }
    if (game.boss_state == 1) {
        game.boss_timer++;
        if (game.boss_timer > 150)
            boss_start();
    }

    update_player();
    update_enemies();
    update_boss();
    update_bullets();
    update_pickups();
    collisions();
    update_explosions();

    draw_world();
    draw_hud();
    if (game.boss_state == 1 && ((game.boss_timer >> 3) & 1))
        text_put(9, 9, "WARNING", PAL_TEXT_RED);
    if (boss.active && boss.phase == 3 && ((g_frame >> 4) & 1))
        text_put(7, 2, "CORE CRITICAL", PAL_TEXT_RED);
}

static void update_clear(void)
{
    game.clear_timer++;
    spr_reset();
    draw_world();
    text_clear();
    text_put(8, 8, "STAGE CLEAR", PAL_TEXT_YELLOW);
    text_put(3, 10, "LIFE BONUS", PAL_TEXT_GRAY);
    text_putn(14, 10, player.lives * 10000, 6, PAL_TEXT_WHITE);
    text_put(3, 11, "BOMB BONUS", PAL_TEXT_GRAY);
    text_putn(14, 11, player.bombs * 5000, 6, PAL_TEXT_WHITE);
    text_put(3, 12, "GRAZE BONUS", PAL_TEXT_GRAY);
    text_putn(14, 12, player.graze * 10, 6, PAL_TEXT_WHITE);
    text_put(3, 14, "TOTAL", PAL_TEXT_CYAN);
    text_putn(10, 14, player.score, 8, PAL_TEXT_CYAN);
    if (game.clear_timer > 240) {
        game.loop++;
        stage_init();
    }
}

static void update_gameover(void)
{
    game.over_timer++;
    spr_reset();
    text_clear();
    text_put(9, 7, "GAME OVER", PAL_TEXT_RED);
    text_put(6, 9, "FINAL SCORE", PAL_TEXT_GRAY);
    text_putn(18, 9, player.score, 8, PAL_TEXT_WHITE);
    if ((game.over_timer >> 5) & 1)
        text_put(10, 12, "PRESS START", PAL_TEXT_YELLOW);
    if (game.over_timer > 60 && (g_keys_pressed & KEY_START))
        title_init();
}

void game_update(void)
{
    REG_TM2CNT_H = 0;
    REG_TM2CNT_L = 0;
    REG_TM2CNT_H = 0x82;
    u16 keys = keys_down();
    g_keys_pressed = keys & ~prev_keys;
    prev_keys = keys;

    update_scrolling();
    update_shake();

    switch (game.state) {
    case STATE_TITLE:
        spr_reset();
        update_title();
        break;
    case STATE_STAGE:
        update_stage();
        break;
    case STATE_CLEAR:
        update_clear();
        break;
    case STATE_GAMEOVER:
        update_gameover();
        break;
    }

    int eb = 0, en = 0;
    for (int i = 0; i < MAX_EBULLETS; i++) if (ebullets[i].alive) eb++;
    for (int i = 0; i < MAX_ENEMIES; i++) if (enemies[i].alive) en++;
    g_dbg[0] = game.state;
    g_dbg[1] = player.score;
    g_dbg[2] = player.lives;
    g_dbg[3] = player.power;
    g_dbg[4] = player.bombs;
    g_dbg[5] = en;
    g_dbg[6] = eb;
    g_dbg[7] = player.x >> 8;
    g_dbg[8] = player.y >> 8;
    g_dbg[9] = boss.hp > 0 ? boss.hp : 0;
    g_dbg[10] = boss.phase;
    g_dbg[11] = player.graze;
    g_dbg[12] = game.stage_time;
    g_dbg[13] = player.mult;
    g_dbg[14] = spr_used();
    g_dbg[15] = game.loop;
    REG_TM2CNT_H = 0;
    cpu_cycles = REG_TM2CNT_L * 64;
    g_dbg[16] = cpu_cycles;
}
