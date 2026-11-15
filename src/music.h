#ifndef ARELIA_MUSIC_H
#define ARELIA_MUSIC_H
/* The soundtrack and the effects: a pattern/order sequencer for the PRG32
 * SID-like synth (instruments in the cartridge's AUD0 block, built by
 * tools/build_audio.py), in stereo.
 *
 * Music: up to six voices on channels 0..5. A pattern is one 4/4 bar of
 * sixteen steps; each voice lists one (pattern, transposition) pair per bar.
 * The score follows the action: every district group has its theme, and
 * each voice plays only in some moods (game_mood): calm exploration has the
 * band without drums, a looter giving chase brings the drums in, a fight
 * (a looter winding up, or a locked focus) speeds the tempo up and fills
 * the drums with sixteenth hats, low health leaves bass, pad and a
 * heartbeat kick at a slower tempo, and the plan or a conversation hushes
 * the band to bass, pad and arpeggio.
 * Effects: two slots on channels 6 and 7, each a short list of (instrument,
 * note, frames) steps panned to the position of its source. The tibia plays
 * on channels 0 and 1 (two pipes, panned apart) while the music is silent.
 *
 * No PRG32 call is made here: every note goes through a callback, so host
 * tests can log what would be played. Call arelia_audio_frame once per game
 * frame (33 ms), after game_step and before clearing game.sound_event. */
#include <stdint.h>
#include "game.h"

#define ARELIA_MUSIC_CHANNELS 6
#define ARELIA_SFX_FIRST 6
#define ARELIA_SFX_SLOTS 2
#define ARELIA_CHANNELS 8

typedef struct {
 uint8_t channel, instrument, note, volume;
 int8_t pan;                   /* -64 left .. 63 right */
 uint8_t on;                   /* 1: note on; 0: note off (release) */
} AreliaNote;
typedef void (*AreliaNoteFn)(void *ctx, const AreliaNote *n);

typedef struct {
 uint16_t song_off;
 int8_t current;               /* song playing, -1 for none */
 uint8_t playing, fps, bars, voices, loop, bar, step, frames, mood, finished;
 uint8_t note_count[ARELIA_MUSIC_CHANNELS];
 int8_t swing[ARELIA_MUSIC_CHANNELS];
 uint16_t sfx_pos[ARELIA_SFX_SLOTS];
 uint8_t sfx_ticks[ARELIA_SFX_SLOTS], sfx_on[ARELIA_SFX_SLOTS];
 int8_t sfx_pan[ARELIA_SFX_SLOTS];
 uint8_t next_slot, tibia_frames;
} AreliaAudio;

enum { ARELIA_SONG_TITLE, ARELIA_SONG_STREETS, ARELIA_SONG_ASHFALL, ARELIA_SONG_FLIGHT,
       ARELIA_SONG_SHORE, ARELIA_SONG_DEATH, ARELIA_SONG_VICTORY, ARELIA_SONG_COUNT };

void arelia_audio_init(AreliaAudio *a);
/* Start a song (one already playing carries on); -1 stops the music. */
void arelia_audio_play(AreliaAudio *a, int song, AreliaNoteFn fn, void *ctx);
/* Play the effect of a sound event, panned -64..63. */
void arelia_audio_sfx(AreliaAudio *a, unsigned event, int pan);
/* Advance the sequencer and the effects by one 33 ms frame. */
void arelia_audio_tick(AreliaAudio *a, AreliaNoteFn fn, void *ctx);
/* The song for a game state (-1: silence, while the tibia is raised). */
int arelia_song_for(const AreliaGame *g);
/* 1 while a looter is attacking (the drums come in): mood DANGER or COMBAT. */
int arelia_danger(const AreliaGame *g);
/* Frames per sixteenth step of the playing song in its current mood. */
unsigned arelia_step_frames(const AreliaAudio *a);
/* One game frame: choose the song, start the frame's effect or tibia note, tick. */
void arelia_audio_frame(AreliaAudio *a, const AreliaGame *g, AreliaNoteFn fn, void *ctx);

/* Pitch of tibia note 0..4 (UP, LEFT, RIGHT, DOWN, A). */
unsigned arelia_tibia_hz(unsigned note);
/* Nearest equal-tempered MIDI note (A4=440 Hz=69) without floating point;
 * 0 Hz returns 0. Result is clamped to 0..127. */
uint8_t arelia_midi_from_hz(unsigned hz);
/* Number of steps of an effect (for tests); 0 for none. */
unsigned arelia_sfx_length(unsigned event);
#endif
