/* Band status text and Hz-to-MIDI conversion used by the PRG32 bridge. */
#include "test_util.h"
#include "../src/music.h"
int main(void){
 static AreliaGame g; char s[ARELIA_STATUS_MAX]; char tiny[4];
 game_init(&g); game_status_text(&g, s, sizeof(s)); assert(!strcmp(s, "POMPEII AD 79"));
 g.mode = MODE_PLAY; g.room = 0; g.rescued = 1; game_status_text(&g, s, sizeof(s)); assert(!strcmp(s, "THE AMPHITHEATRE SAVED 1/10"));
 g.room = 4; g.rescued = 31; g.song_known = 1; game_status_text(&g, s, sizeof(s)); assert(!strcmp(s, "HOUSE OF THE VETTII SAVED 5/10 SONG"));
 g.room = 1; game_status_text(&g, s, sizeof(s)); assert(!strcmp(s, "VIA DELL'ABBONDANZA SAVED 5/10 SONG"));
 g.mode = MODE_DEAD; game_status_text(&g, s, sizeof(s)); assert(!strcmp(s, "ASH AND SILENCE"));
 g.mode = MODE_PLAY; g.room = 9; g.rescued = 511; game_status_text(&g, s, sizeof(s)); assert(!strcmp(s, "THE SARNO SHORE SAVED 9/10 SONG"));
 g.mode = MODE_DEAD; game_status_text(&g, s, sizeof(s)); assert(!strcmp(s, "ASH AND SILENCE"));
 g.mode = MODE_WON; g.rescued = 1023; game_status_text(&g, s, sizeof(s)); assert(!strcmp(s, "SURVIVORS SAVED 10/10"));
 memset(tiny, 'x', sizeof(tiny)); game_status_text(&g, tiny, sizeof(tiny)); assert(!strcmp(tiny, "SUR"));
 assert(arelia_midi_from_hz(0) == 0);
 assert(arelia_midi_from_hz(440) == 69 && arelia_midi_from_hz(349) == 65 && arelia_midi_from_hz(262) == 60);
 assert(arelia_midi_from_hz(294) == 62 && arelia_midi_from_hz(587) == 74 && arelia_midi_from_hz(523) == 72);
 assert(arelia_midi_from_hz(220) == 57 && arelia_midi_from_hz(131) == 48 && arelia_midi_from_hz(1047) == 84);
 assert(arelia_midi_from_hz(370) == 66 && arelia_midi_from_hz(20000) <= 127);
 puts("Status band and MIDI pitch test passed");
 return 0;
}
