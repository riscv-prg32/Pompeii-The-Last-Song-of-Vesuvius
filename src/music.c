/* The soundtrack sequencer and the effects player; see music.h. The score
 * itself is data in src/gen/music.inc (tools/build_audio.py). */
#include "music.h"
#include "gen/music.inc"

typedef char sfx_table_matches_events[SFX_EVENTS == SND_COUNT ? 1 : -1];
typedef char song_table_matches[SONG_COUNT == ARELIA_SONG_COUNT ? 1 : -1];

#define SFX_VOLUME 240
#define TIBIA_FRAMES 13
static const uint16_t tibia_hz[5] = {294, 349, 440, 587, 523};   /* D4 F4 A4 D5 C5 */

static void emit(AreliaNoteFn fn, void *ctx, unsigned ch, unsigned inst, int note, unsigned vol, int pan, unsigned on){
 AreliaNote n;
 if(!fn) return;
 if(note < 0) note = 0;
 if(note > 127) note = 127;
 if(pan < -64) pan = -64;
 if(pan > 63) pan = 63;
 n.channel = (uint8_t)ch; n.instrument = (uint8_t)inst; n.note = (uint8_t)note; n.volume = (uint8_t)vol;
 n.pan = (int8_t)pan; n.on = (uint8_t)on;
 fn(ctx, &n);
}

void arelia_audio_init(AreliaAudio *a){
 uint8_t *raw = (uint8_t *)a; unsigned i;
 for(i = 0; i < sizeof(*a); i++) raw[i] = 0;
 a->current = -1;
}

static void stop_music(AreliaAudio *a, AreliaNoteFn fn, void *ctx){
 unsigned v;
 if(a->playing) for(v = 0; v < a->voices; v++) emit(fn, ctx, v, 0, 0, 0, 0, 0);
 a->playing = 0; a->current = -1;
}

void arelia_audio_play(AreliaAudio *a, int song, AreliaNoteFn fn, void *ctx){
 const uint8_t *d; unsigned v;
 if(song == a->current && (a->playing || a->finished)) return;
 stop_music(a, fn, ctx);
 a->finished = 0;
 if(song < 0 || song >= SONG_COUNT) return;
 a->song_off = song_offsets[song]; d = song_data + a->song_off;
 a->fps = d[0]; a->bars = d[1]; a->voices = d[2]; a->loop = d[3];
 a->bar = 0; a->step = 0; a->frames = 1; a->playing = 1; a->current = (int8_t)song;
 for(v = 0; v < ARELIA_MUSIC_CHANNELS; v++){a->note_count[v] = 0; a->swing[v] = 1;}
}

static const uint8_t *voice_header(const AreliaAudio *a, unsigned v){
 return song_data + a->song_off + 4 + v * (MUSIC_VOICE_HEADER + a->bars * 2u);
}

unsigned arelia_step_frames(const AreliaAudio *a){
 unsigned f = a->fps;
 if(a->mood == MOOD_COMBAT && f > 2) f--;          /* the fight hurries the band */
 if(a->mood == MOOD_PERIL) f++;                    /* low health: a slow heartbeat */
 return f;
}

static void music_step(AreliaAudio *a, AreliaNoteFn fn, void *ctx){
 unsigned v, mood_bit = 1u << a->mood;
 for(v = 0; v < a->voices; v++){
  const uint8_t *h = voice_header(a, v), *order = h + MUSIC_VOICE_HEADER + a->bar * 2;
  uint8_t value = music_patterns[order[0] * MUSIC_STEPS + a->step];
  if(!(h[7] & mood_bit)){                          /* this voice rests in this mood */
   if(value != MUSIC_HOLD) emit(fn, ctx, v, 0, 0, 0, 0, 0);
   continue;
  }
  if(h[2]){                                        /* the drums */
   if(a->mood == MOOD_PERIL && value >= h[2]) value = MUSIC_OFF;           /* the kick alone: a heartbeat */
   if(a->mood == MOOD_COMBAT && value <= MUSIC_OFF && (a->step & 1)) value = MUSIC_COMBAT_HAT;  /* sixteenth hats */
  }
  if(value == MUSIC_OFF) emit(fn, ctx, v, 0, 0, 0, 0, 0);
  else if(value != MUSIC_HOLD){
   int note = value, inst = h[0], pan = (int8_t)h[5];
   if(h[2] && value >= h[2]) inst = h[1];          /* drum split */
   if(!h[2]) note += (int8_t)order[1];             /* transposition */
   if(h[3] > 1) inst += a->note_count[v] % h[3];   /* pulse-width or filter sweep */
   a->note_count[v]++;
   if(h[6]){a->swing[v] = (int8_t)-a->swing[v]; pan += a->swing[v] * (int)h[6];}   /* ping-pong */
   emit(fn, ctx, v, (unsigned)inst, note, h[4], pan, 1);
  }
 }
 if(++a->step >= MUSIC_STEPS){
  a->step = 0;
  if(++a->bar >= a->bars){
   a->bar = 0;
   if(!a->loop){unsigned k; for(k = 0; k < a->voices; k++) emit(fn, ctx, k, 0, 0, 0, 0, 0); a->playing = 0; a->finished = 1;}
  }
 }
}

unsigned arelia_sfx_length(unsigned event){
 unsigned n = 0, p;
 if(event >= SFX_EVENTS) return 0;
 for(p = sfx_offsets[event]; sfx_data[p] != 255; p += 3) n++;
 return n;
}

void arelia_audio_sfx(AreliaAudio *a, unsigned event, int pan){
 unsigned k, i;
 if(!arelia_sfx_length(event)) return;
 k = a->next_slot;
 for(i = 0; i < ARELIA_SFX_SLOTS; i++){unsigned s = (a->next_slot + i) % ARELIA_SFX_SLOTS; if(!a->sfx_on[s]){k = s; break;}}
 a->next_slot = (uint8_t)((k + 1) % ARELIA_SFX_SLOTS);
 a->sfx_pos[k] = sfx_offsets[event]; a->sfx_ticks[k] = 1; a->sfx_on[k] = 1;
 a->sfx_pan[k] = (int8_t)(pan < -64 ? -64 : pan > 63 ? 63 : pan);
}

void arelia_audio_tick(AreliaAudio *a, AreliaNoteFn fn, void *ctx){
 unsigned k;
 if(a->playing && --a->frames == 0){a->frames = (uint8_t)arelia_step_frames(a); music_step(a, fn, ctx);}
 for(k = 0; k < ARELIA_SFX_SLOTS; k++){
  const uint8_t *s;
  if(!a->sfx_on[k] || --a->sfx_ticks[k]) continue;
  s = sfx_data + a->sfx_pos[k];
  if(s[0] == 255){emit(fn, ctx, ARELIA_SFX_FIRST + k, 0, 0, 0, 0, 0); a->sfx_on[k] = 0; continue;}
  emit(fn, ctx, ARELIA_SFX_FIRST + k, s[0], s[1], SFX_VOLUME, a->sfx_pan[k], 1);
  a->sfx_ticks[k] = s[2]; a->sfx_pos[k] = (uint16_t)(a->sfx_pos[k] + 3);
 }
 if(a->tibia_frames && --a->tibia_frames == 0){emit(fn, ctx, 0, 0, 0, 0, 0, 0); emit(fn, ctx, 1, 0, 0, 0, 0, 0);}
}

int arelia_danger(const AreliaGame *g){
 unsigned m = game_mood(g);
 return m == MOOD_DANGER || m == MOOD_COMBAT;
}

int arelia_song_for(const AreliaGame *g){
 switch(g->mode){
  case MODE_TITLE: return ARELIA_SONG_TITLE;
  case MODE_DEAD: return ARELIA_SONG_DEATH;
  case MODE_WON: return ARELIA_SONG_VICTORY;
  default:
   if(g->action == ACT_TIBIA) return -1;
   /* The streets of the east, the high town of Regio VI, the flight from the
    * Forum through the gate, and the road down to the sea. */
   return g->room < 3 ? ARELIA_SONG_STREETS : g->room < WORLD_FORUM_ROOM ? ARELIA_SONG_ASHFALL
        : g->room < WORLD_WALLED_ROOMS ? ARELIA_SONG_FLIGHT : ARELIA_SONG_SHORE;
 }
}

void arelia_audio_frame(AreliaAudio *a, const AreliaGame *g, AreliaNoteFn fn, void *ctx){
 arelia_audio_play(a, arelia_song_for(g), fn, ctx);
 a->mood = (uint8_t)game_mood(g);
 if(g->sound_event >= SND_NOTE0 && g->sound_event < SND_NOTE0 + 5){
  /* The tibia: two reed pipes, a fifth's octave apart and panned apart. */
  int note = arelia_midi_from_hz(tibia_hz[g->sound_event - SND_NOTE0]);
  emit(fn, ctx, 0, INST_TIBIA, note, 250, -30, 1);
  emit(fn, ctx, 1, INST_TIBIA2, note + 12, 170, 30, 1);
  a->tibia_frames = TIBIA_FRAMES;
 } else if(g->sound_event) arelia_audio_sfx(a, g->sound_event, g->sound_pan);
 arelia_audio_tick(a, fn, ctx);
}

unsigned arelia_tibia_hz(unsigned note){return note < 5 ? tibia_hz[note] : 0;}

uint8_t arelia_midi_from_hz(unsigned hz){
 /* C4..C5 in 1/16 Hz; the 13th entry rounds up into the next octave. */
 static const uint16_t c4[13] = {4186,4435,4699,4978,5274,5588,5920,6272,6645,7040,7459,7902,8372};
 uint32_t h; int octave = 0, best = 0, i, note; uint32_t distance = 0xffffffffu;
 if(!hz) return 0;
 if(hz > 20000u) hz = 20000u;
 h = (uint32_t)hz * 16u;
 while(h < 4067u){h *= 2u; octave--;}
 while(h >= 8134u){h /= 2u; octave++;}
 for(i = 0; i < 13; i++){uint32_t d = h > c4[i] ? h - c4[i] : c4[i] - h; if(d < distance){distance = d; best = i;}}
 note = 60 + octave * 12 + best;
 if(note < 0) note = 0;
 if(note > 127) note = 127;
 return (uint8_t)note;
}
