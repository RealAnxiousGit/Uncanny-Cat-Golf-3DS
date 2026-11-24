// Sound effects and music from the game's own Ogg files (decoded with Tremor).
#pragma once
#include <stdbool.h>
#include <stddef.h>

bool audio_init(void);
void audio_exit(void);
// Loads (once) and plays a sound from romfs:/sfx/<rel>. pitch 1 = normal.
void sfx_play(const char *rel, float pitch, float volume);
void sfx_preload(const char *rel);
// one looping sound (smiley_ring.gd timeSound); pitch <= 0 stops it
void sfx_loop(const char *rel, float pitch);
// Music by the game's Master.Music number (index in romfs:/music/index.txt); -2 stops.
void music_play(int id);
void music_play_file(const char *rel, bool loop, float loop_offset);
void music_set_pitch(float pitch);
void music_set_paused(bool paused);
bool music_is_playing(void);
void music_update(void);  // call once per frame (does nothing while the worker runs)
int music_beat(void);      // the music's current beat (from its BPM), -1 if unknown
// the worker thread's share: streams music and decodes queued sounds; true if it did something
bool audio_bg_step(void);
void audio_bg_set(bool on);
void audio_set_volumes(float master, float music, float sound);
void audio_evict_unused(size_t target_free);
