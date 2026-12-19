#ifndef AUDIO_H
#define AUDIO_H

void audio_init(void);
void audio_music_start(int track);
void audio_music_stop(void);
void sfx_shoot(void);
void sfx_hit(void);
void sfx_explode(void);
void sfx_big_explode(void);
void sfx_pickup(void);
void sfx_bomb(void);
void sfx_death(void);
void sfx_warning(void);
void sfx_graze(void);
void audio_update(void);

#endif
