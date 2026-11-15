/* Audio: every sound event has an effect, every scene its music, notes stay on
 * the eight stereo synth channels, the drums answer danger, the tibia silences
 * the band; video: frames are mostly scene and interface colours stay fixed. */
#include "test_util.h"
#include "../src/music.h"
static unsigned ons, offs, per_channel[ARELIA_CHANNELS], left, right;
static void log_note(void *ctx, const AreliaNote *n){
 (void)ctx;
 assert(n->channel < ARELIA_CHANNELS && n->pan >= -64 && n->pan <= 63);
 if(!n->on){offs++; return;}
 assert(n->instrument < 32 && n->note >= 24 && n->note <= 108 && n->volume >= 150);
 ons++; per_channel[n->channel]++;
 if(n->pan < -20) left++;
 if(n->pan > 20) right++;
}
static void reset(void){unsigned i; ons = offs = left = right = 0; for(i = 0; i < ARELIA_CHANNELS; i++) per_channel[i] = 0;}
int main(void){
 static AreliaGame g; static uint8_t fb[ARELIA_RW * ARELIA_RH]; static uint32_t pal[256];
 static AreliaAudio a; unsigned e, k, i, plain, danger;
 for(e = SND_KEY; e < SND_COUNT; e++) assert(arelia_sfx_length(e) >= 1 && arelia_sfx_length(e) <= 8);
 assert(!arelia_sfx_length(0) && !arelia_sfx_length(99));
 /* Effects play on channels 6 and 7, at the requested stereo position. */
 arelia_audio_init(&a); reset(); arelia_audio_sfx(&a, SND_RESCUE, -60); arelia_audio_sfx(&a, SND_HIT, 60);
 for(k = 0; k < 60; k++) arelia_audio_tick(&a, log_note, 0);
 assert(per_channel[6] && per_channel[7] && left && right && !per_channel[0]);
 for(e = 0; e < 5; e++){assert(arelia_tibia_hz(e)); for(k = 0; k < e; k++) assert(arelia_midi_from_hz(arelia_tibia_hz(e)) != arelia_midi_from_hz(arelia_tibia_hz(k)));}
 /* Every song plays a full stereo arrangement. */
 for(e = 0; e < ARELIA_SONG_COUNT; e++){
  arelia_audio_init(&a); reset(); arelia_audio_play(&a, (int)e, log_note, 0);
  for(k = 0; k < 900; k++) arelia_audio_tick(&a, log_note, 0);
  assert(ons > (e == ARELIA_SONG_DEATH ? 20u : 60u) && per_channel[0] && per_channel[1] && per_channel[2]);
  if(e != ARELIA_SONG_DEATH) assert(left && right && per_channel[3]);
 }
 /* The death lament plays once and stays silent. */
 assert(!a.playing || a.current != ARELIA_SONG_DEATH);
 /* In play the drums come in only while a looter attacks. */
 start_game(&g);
 for(i = 0; i < g.ent_count; i++) if(g.ent[i].type == E_LOOTER) g.ent[i].state = AI_IDLE;
 arelia_audio_init(&a); reset(); for(k = 0; k < 600; k++) arelia_audio_frame(&a, &g, log_note, 0);
 plain = per_channel[5]; assert(a.current == ARELIA_SONG_STREETS && !plain);
 g.ent[3].state = AI_CHASE; reset(); for(k = 0; k < 600; k++) arelia_audio_frame(&a, &g, log_note, 0);
 danger = per_channel[5]; assert(danger > 40);
 /* The tibia silences the band and plays two panned pipes. */
 g.action = ACT_TIBIA; reset(); g.sound_event = SND_NOTE0 + 2; arelia_audio_frame(&a, &g, log_note, 0); g.sound_event = 0;
 for(k = 0; k < 100; k++) arelia_audio_frame(&a, &g, log_note, 0);
 assert(ons == 2 && a.current == -1 && left == 1 && right == 1);
 /* Each part of the route has its theme; the ending its own. */
 g.action = ACT_NONE; g.room = 0; assert(arelia_song_for(&g) == ARELIA_SONG_STREETS);
 g.room = WORLD_ALTAR_ROOM; assert(arelia_song_for(&g) == ARELIA_SONG_ASHFALL);
 g.room = 5; assert(arelia_song_for(&g) == ARELIA_SONG_ASHFALL);
 g.room = WORLD_FORUM_ROOM; assert(arelia_song_for(&g) == ARELIA_SONG_FLIGHT);
 g.room = WORLD_SEAL_ROOM; assert(arelia_song_for(&g) == ARELIA_SONG_FLIGHT);
 g.room = WORLD_LAST; assert(arelia_song_for(&g) == ARELIA_SONG_SHORE);
 g.mode = MODE_WON; assert(arelia_song_for(&g) == ARELIA_SONG_VICTORY);
 g.mode = MODE_DEAD; assert(arelia_song_for(&g) == ARELIA_SONG_DEATH);
 /* The score follows the action: the moods of the game ... */
 start_game(&g);
 for(i = 0; i < g.ent_count; i++) if(g.ent[i].type == E_LOOTER) g.ent[i].state = AI_IDLE;
 assert(game_mood(&g) == MOOD_CALM);
 g.ent[3].state = AI_CHASE; assert(game_mood(&g) == MOOD_DANGER && arelia_danger(&g));
 g.ent[3].state = AI_WINDUP; assert(game_mood(&g) == MOOD_COMBAT && arelia_danger(&g));
 g.ent[3].state = AI_IDLE; g.focus = 4; assert(game_mood(&g) == MOOD_COMBAT); g.focus = 0;
 g.hp = 2; assert(game_mood(&g) == MOOD_PERIL); g.hp = ARELIA_HP_MAX;
 g.map_open = 1; assert(game_mood(&g) == MOOD_QUIET); g.map_open = 0;
 g.dialogue = 2; assert(game_mood(&g) == MOOD_QUIET); g.dialogue = 0;
 steps(&g, 1, 0); assert(g.mood == game_mood(&g));
 /* ... change the band: a fight is faster and busier than a chase, low
  * health is slow, with the kick alone, and the plan silences the lead and
  * the drums. */
 {unsigned chase_hz, fight_hz, peril_hz, quiet_lead, calm_lead, fight_frames, chase_frames, peril_frames;
  g.ent[3].state = AI_CHASE; arelia_audio_init(&a); reset(); for(k = 0; k < 600; k++) arelia_audio_frame(&a, &g, log_note, 0);
  chase_hz = per_channel[5]; chase_frames = arelia_step_frames(&a);
  g.ent[3].state = AI_WINDUP; reset(); for(k = 0; k < 600; k++) arelia_audio_frame(&a, &g, log_note, 0);
  fight_hz = per_channel[5]; fight_frames = arelia_step_frames(&a);
  assert(fight_frames < chase_frames && fight_hz > chase_hz * 3 / 2);
  g.ent[3].state = AI_IDLE; g.hp = 1; reset(); for(k = 0; k < 600; k++) arelia_audio_frame(&a, &g, log_note, 0);
  peril_hz = per_channel[5]; peril_frames = arelia_step_frames(&a);
  assert(peril_frames > chase_frames && peril_hz > 0 && peril_hz < chase_hz && !per_channel[1] && per_channel[0] && per_channel[3]);
  g.hp = ARELIA_HP_MAX; reset(); for(k = 0; k < 600; k++) arelia_audio_frame(&a, &g, log_note, 0); calm_lead = per_channel[1];
  g.map_open = 1; reset(); for(k = 0; k < 600; k++) arelia_audio_frame(&a, &g, log_note, 0); quiet_lead = per_channel[1];
  assert(calm_lead > 20 && !quiet_lead && !per_channel[5] && per_channel[2] && per_channel[3]);
  g.map_open = 0;}
 /* The interface colours stay fixed while the world darkens. */
 game_init(&g); game_palette(&g, pal); k = pal[242]; g.palette_phase = ARELIA_ROOMS; game_palette(&g, pal); assert(pal[242] == k);
 /* Frames are mostly scene, not a blank screen. */
 start_game(&g); steps(&g, 10, ARELIA_INPUT_UP); game_render(&g, fb);
 for(i = 0, k = 0; i < sizeof(fb); i++) if(fb[i] < 240) k++;
 assert(k > sizeof(fb) * 8 / 10);
 printf("Audio and video test passed: %u drum notes in danger, %u without\n", danger, plain);
 return 0;
}
