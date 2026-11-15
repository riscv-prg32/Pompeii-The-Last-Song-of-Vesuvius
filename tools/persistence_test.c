/* Room persistence through the real exits: keys, doors and defeated looters
 * stay as left; walking through the doorways changes district, and the
 * exits sit on the edges that face the neighbouring districts. */
#include "test_util.h"
int main(void){
 static AreliaGame g; int i, n;
 start_game(&g);
 /* Take the arena's key by walking onto it. */
 game_debug_enter(&g, 0, CELLQ(11.5), CELLQ(6.5), 0);
 g.ent[3].alive = g.ent[4].alive = 0;
 steps(&g, 30, ARELIA_INPUT_UP); assert(g.keys == 1 && (g.gone[0] & 2)); close_dialogue(&g);
 /* Defeat a looter on the sand. */
 game_debug_enter(&g, 0, CELLQ(10.5), CELLQ(16.0), 0);
 for(n = 0; n < 40 && g.ent[3].alive && g.ent[3].state != AI_FALL; n++){tap(&g, ARELIA_INPUT_A); steps(&g, 14, 0);}
 assert(g.gone[0] & 8);
 /* Bumping the locked west door with the key opens it; then west along Via dell'Abbondanza. */
 game_debug_enter(&g, 0, CELLQ(1.6), CELLQ(10.5), 768); g.ent[4].alive = 0;
 steps(&g, 6, ARELIA_INPUT_UP); assert(!g.keys && g.ent[0].state == 1 && (g.gone[0] & 1));
 close_dialogue(&g);
 for(n = 0; n < 120 && g.room == 0; n++) game_step(&g, ARELIA_INPUT_UP);
 assert(g.room == 1 && g.px > CELLQ(13) && g.pyaw == 768);     /* in from the street's east end */
 /* Back east through the street into the Amphitheatre's west gate. */
 for(n = 0; n < 120 && g.room == 1; n++) game_step(&g, ARELIA_INPUT_DOWN);
 assert(g.room == 0 && g.px < CELLQ(2));
 assert(!g.ent[0].alive && !g.ent[1].alive && !g.ent[3].alive && g.ent[2].alive);
 for(i = 0; i < 40; i++) game_step(&g, 0);
 /* Dying keeps the progress and restarts at the district entrance. */
 g.hp = 1; g.invuln = 0;
 g.mode = MODE_DEAD; g.story = 0; steps(&g, 40, 0); tap(&g, ARELIA_INPUT_START);
 assert(g.mode == MODE_PLAY && g.hp == ARELIA_HP_MAX && (g.gone[0] & 8) && !g.ent[3].alive);
 puts("Room persistence test passed");
 return 0;
}
