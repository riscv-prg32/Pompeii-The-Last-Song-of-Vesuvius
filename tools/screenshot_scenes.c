/* Capture actual game_render() output from deterministic game states,
 * at the native 320x200 of the PRG32 viewport. */
#include "../src/game.h"
#include <stdio.h>
#include <string.h>
static uint8_t fb[ARELIA_RW * ARELIA_RH];
static uint32_t pal[256];
static AreliaGame game;
static int save(const char *folder, const char *name){
 char path[512]; FILE *out; int x, y;
 if(snprintf(path, sizeof(path), "%s/%s", folder, name) >= (int)sizeof(path)) return 1;
 game_render(&game, fb); game_palette(&game, pal);
 out = fopen(path, "wb"); if(!out) return 2;
 fprintf(out, "P6\n%d %d\n255\n", ARELIA_WIDTH, ARELIA_HEIGHT);
 for(y = 0; y < ARELIA_HEIGHT; y++) for(x = 0; x < ARELIA_WIDTH; x++){
  uint32_t c = pal[fb[y * ARELIA_RW + x]];
  fputc((int)((c >> 16) & 255u), out); fputc((int)((c >> 8) & 255u), out); fputc((int)(c & 255u), out);
 }
 return fclose(out) != 0;
}
static void steps(int n, unsigned b){while(n-- > 0) game_step(&game, b);}
#define Q(c) ((int)((c) * 256))
static void enter(unsigned room, double x, double z, int yaw){game_init(&game); game_debug_enter(&game, room, Q(x), Q(z), yaw); steps(4, 0);}
int main(int argc, char **argv){
 int err = 0;
 if(argc != 2) return 2;
 game_init(&game); steps(40, 0); err |= save(argv[1], "title.ppm");
 /* The Amphitheatre, just after START: the banner and the small plan. */
 game_init(&game); game_step(&game, ARELIA_INPUT_START); game.dialogue = 0;
 steps(20, ARELIA_INPUT_UP); err |= save(argv[1], "amphitheatre.ppm");
 /* The opening line. */
 game_init(&game); game_step(&game, ARELIA_INPUT_START); steps(60, 0); err |= save(argv[1], "dialogue.ppm");
 /* Via dell'Abbondanza, looking west down the street. */
 enter(1, 13.0, 9.5, 768); err |= save(argv[1], "abbondanza.ppm");
 /* The Stabian Baths palaestra. */
 enter(2, 9.5, 9.6, 800); err |= save(argv[1], "baths.ppm");
 /* The Castellum Aquae altar with the tibia raised. */
 enter(3, 7.5, 7.5, 0);
 game_step(&game, ARELIA_INPUT_TIBIA); game_step(&game, 0); game_step(&game, ARELIA_INPUT_UP); game_step(&game, 0);
 game_step(&game, ARELIA_INPUT_LEFT); game_step(&game, 0); err |= save(argv[1], "tibia.ppm");
 /* The House of the Vettii atrium. */
 enter(4, 7.5, 11.5, 0); err |= save(argv[1], "vettii.ppm");
 /* The House of the Faun: the atrium and the bronze dancing faun. */
 enter(5, 10.0, 17.0, 760); game.ent[2].alive = game.ent[3].alive = 0; steps(10, 0); err |= save(argv[1], "faun.ppm");
 /* The Forum: focus on a looter and strike. */
 enter(WORLD_FORUM_ROOM, 5.5, 10.5, 0); game.ent[5].alive = 0;
 game_step(&game, ARELIA_INPUT_FOCUS); steps(30, 0); steps(3, ARELIA_INPUT_UP);
 game_step(&game, ARELIA_INPUT_A); steps(5, 0); err |= save(argv[1], "forum.ppm");
 /* The city plan (START during play). */
 enter(WORLD_FORUM_ROOM, 7.5, 12.5, 0); game.rescued = 63; game_step(&game, ARELIA_INPUT_START); game_step(&game, 0); err |= save(argv[1], "map.ppm");
 /* Porta Marina: the Sibyl's seal in the gate. */
 enter(WORLD_SEAL_ROOM, 6.5, 10.5, 768);
 {unsigned i; for(i = 1; i < 60; i++) if(strstr(game_dialogue_text(i), "seal holds")) game.dialogue = (uint8_t)i;}
 game.dialogue_t = 60;
 err |= save(argv[1], "marina.ppm");
 /* The Suburban Baths under the walls. */
 enter(8, 3.5, 10.0, 200); game.ent[2].alive = game.ent[3].alive = 0; steps(6, 0); err |= save(argv[1], "suburban.ppm");
 /* The shore of the Sarno: the pier and the boats. */
 enter(WORLD_LAST, 10.5, 10.5, 768); game.ent[3].alive = game.ent[4].alive = 0; steps(6, 0); err |= save(argv[1], "shore.ppm");
 /* The ending. */
 game.dialogue = 0; game.rescued = (1u << ARELIA_ROOMS) - 1u; game.mode = MODE_WON; game.palette_phase = ARELIA_ROOMS; game.story = 0;
 steps(320, 0); err |= save(argv[1], "ending.ppm");
 return err ? 1 : 0;
}
