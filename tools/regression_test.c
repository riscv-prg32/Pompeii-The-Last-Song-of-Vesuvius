/* Level data, topography and renderer invariants. */
#include "test_util.h"
#include "../src/r3d.h"
static int solid_cell(unsigned r, int x, int z){
 char t = world_cell(r, x, z);
 return t == T_WALL || t == T_WATER || t == T_LOW || t == T_COLUMN || t == T_TREE || t == T_AMPHORA || t == T_FOUNTAIN || t == T_MILL;
}
static int count_tile(unsigned r, char t){int x, z, n = 0; for(z = 0; z < WORLD_H; z++) for(x = 0; x < WORLD_W; x++) n += world_cell(r, x, z) == t; return n;}
static int on_border(int x, int z){return x == 0 || z == 0 || x == WORLD_W - 1 || z == WORLD_H - 1;}
static const int8_t inx[4] = {0, -1, 0, 1}, inz[4] = {1, 0, -1, 0};
/* Point in polygon (even-odd) on the plan. */
static int inside(int x, int y, const uint8_t (*p)[2], int n){
 int i, j, c = 0;
 for(i = 0, j = n - 1; i < n; j = i++){
  int xi = p[i][0], yi = p[i][1], xj = p[j][0], yj = p[j][1];
  if((yi > y) != (yj > y)){
   /* x < xi + (xj - xi) * (y - yi) / (yj - yi), without division */
   int lhs = (x - xi) * (yj - yi), rhs = (xj - xi) * (y - yi);
   if(yj > yi ? lhs < rhs : lhs > rhs) c = !c;
  }
 }
 return c;
}
/* Distance (plan units x 100) east of the coastline at the same y: > 0 inland. */
static int coast_side(int x, int y){
 int i;
 for(i = 0; i + 1 < WORLD_COAST_POINTS; i++){
  int x0 = world_plan_coast[i][0], y0 = world_plan_coast[i][1], x1 = world_plan_coast[i + 1][0], y1 = world_plan_coast[i + 1][1];
  if(y >= y0 && y <= y1) return x * 100 - (x0 * 100 + (x1 - x0) * 100 * (y - y0) / (y1 - y0));
 }
 return x * 100;
}
int main(void){
 static AreliaGame g; static uint8_t fb[ARELIA_RW * ARELIA_RH + 32]; unsigned r, i, k, yaw;
 for(r = 0; r < WORLD_ROOMS; r++){
  int citizens = 0, x, z, e;
  for(i = 0; i < WORLD_H; i++) assert(strlen(world_maps[r][i]) == WORLD_W);
  for(i = 0; i < WORLD_MAX_ENT; i++){
   const WorldSpawn *s = &world_spawns[r][i];
   if(s->type == E_NONE) break;
   if(s->type != E_BOAT) assert(!solid_cell(r, s->x2 / 2, s->z2 / 2));
   if(s->type == E_CITIZEN){
    citizens++;
    /* Every district but the first has rubble near its citizen. */
    assert((r == 0) == (s->param == 255));
    if(s->param != 255){
     const WorldSpawn *h = &world_spawns[r][s->param];
     assert(s->param < i && h->type == E_RUBBLE);
     assert(h->x2 / 2 != s->x2 / 2 || h->z2 / 2 != s->z2 / 2);   /* rubble never covers a citizen */
    }
   }
  }
  assert(citizens == 1);
  /* The plan: districts 0..7 inside the walls, the baths and the shore
   * outside, all on the frame and east of the shoreline. */
  assert(world_plan_xy[r][0] < WORLD_PLAN_W && world_plan_xy[r][1] < WORLD_PLAN_H);
  assert(inside(world_plan_xy[r][0], world_plan_xy[r][1], world_plan_walls, WORLD_PLAN_POINTS) == (r < WORLD_WALLED_ROOMS));
  assert(coast_side(world_plan_xy[r][0], world_plan_xy[r][1]) > 0);
  /* One way back (S) and one way on (D, none at the sea), each on the map's edge,
   * with an open cell a step inside. */
  assert(count_tile(r, T_SOUTH) == 1 && count_tile(r, T_DOOR) == (r == WORLD_LAST ? 0 : 1));
  assert(world_find(r, T_SOUTH, &x, &z) && on_border(x, z));
  e = world_edge_of(x, z); assert(!solid_cell(r, x + inx[e], z + inz[e]));
  if(r < WORLD_LAST){
   int dx, dz, de, sx, sz, se;
   assert(world_find(r, T_DOOR, &dx, &dz) && on_border(dx, dz));
   de = world_edge_of(dx, dz); assert(!solid_cell(r, dx + inx[de], dz + inz[de]));
   /* Topography: the way on leaves by the edge facing the next district,
    * which is entered by the opposite edge... */
   assert(world_find(r + 1, T_SOUTH, &sx, &sz)); se = world_edge_of(sx, sz);
   assert(se == ((de + 2) & 3));
   /* ...and the city plan agrees on the direction. */
   {int px = world_plan_xy[r + 1][0] - world_plan_xy[r][0], py = world_plan_xy[r + 1][1] - world_plan_xy[r][1];
    int ax = px < 0 ? -px : px, ay = py < 0 ? -py : py;
    switch(de){
     case EDGE_WEST: assert(px < 0 && ax > ay); break;
     case EDGE_EAST: assert(px > 0 && ax > ay); break;
     case EDGE_NORTH: assert(py < 0 && ay > ax); break;
     default: assert(py > 0 && ay > ax); break;
    }}
  }
 }
 /* The walls stand on the lava spur, which stands back from the sea; the
  * gates are on the walls. */
 for(i = 0; i < WORLD_PLAN_POINTS; i++){
  assert(inside(world_plan_walls[i][0], world_plan_walls[i][1], world_plan_plateau, WORLD_PLAN_POINTS));
  assert(coast_side(world_plan_plateau[i][0], world_plan_plateau[i][1]) > 3000);
 }
 for(i = 0; i < WORLD_GATES; i++){
  int best = 1 << 30;
  for(k = 0; k < WORLD_PLAN_POINTS; k++){
   int dx = world_plan_gates[i][0] - world_plan_walls[k][0], dy = world_plan_gates[i][1] - world_plan_walls[k][1];
   if(dx * dx + dy * dy < best) best = dx * dx + dy * dy;
  }
  assert(best <= 16);
 }
 /* The shore of AD 79 lies about 1 km (800-1100 m) west-south-west of Porta Marina. */
 {int dx = world_plan_xy[WORLD_LAST][0] - world_plan_gates[WORLD_GATES - 1][0], dy = world_plan_xy[WORLD_LAST][1] - world_plan_gates[WORLD_GATES - 1][1];
  int d = (int)r3d_dist(dx * 16, dy * 16) / 16;
  assert(dx < 0 && dy > 0 && -dx > dy && d >= 80 && d <= 110);
  assert(coast_side(world_plan_xy[WORLD_LAST][0], world_plan_xy[WORLD_LAST][1]) < 2000);}   /* within 200 m of the beach */
 /* The Sarno reaches the sea; Vesuvius lies north-north-west of the Forum. */
 assert(coast_side(world_plan_sarno[WORLD_SARNO_POINTS - 1][0], world_plan_sarno[WORLD_SARNO_POINTS - 1][1]) <= 100);
 assert(world_plan_vesuvius[1] == 0 && world_plan_vesuvius[0] > world_plan_xy[WORLD_FORUM_ROOM][0] - 20 && world_plan_vesuvius[0] < world_plan_xy[WORLD_FORUM_ROOM][0] + 10);
 /* Every dialogue line fits the box (three lines, 288 pixels) with glyphs the font has. */
 for(i = 1; i < 60; i++){
  const char *s = game_dialogue_text(i); char line[96]; unsigned n = 0, lines = 1, start = 0;
  if(!s[0]) continue;
  for(k = 0; s[k] && k < 16; k++) if(s[k] == ':'){start = k + 2; break;}
  for(k = start; ; k++){
   if(s[k] == '|' || !s[k]){line[n] = 0; assert(r3d_text_width(line, 1) <= 288); n = 0; if(!s[k]) break; lines++; continue;}
   assert(s[k] >= 32 && s[k] <= 126 && n < sizeof(line) - 1);
   line[n++] = s[k];
  }
  assert(lines <= 3);
 }
 for(r = 0; r < WORLD_ROOMS; r++) assert(r3d_text_width(world_room_names[r], 2) <= 300);
 /* The renderer stays inside the frame from any camera in any district. */
 memset(fb + ARELIA_RW * ARELIA_RH, 0x5a, 32);
 start_game(&g);
 for(r = 0; r < WORLD_ROOMS; r++) for(k = 0; k < 40; k++){
  int x = 300 + (int)(k * 911 % 3500), z = 300 + (int)(k * 577 % 4600);
  if(solid_cell(r, x >> 8, z >> 8)) continue;
  for(yaw = 0; yaw < 1024; yaw += 128){
   game_debug_enter(&g, r, x, z, (int)yaw); g.ticks = k * 13; g.banner_t = (uint8_t)(k & 1 ? 90 : 0);
   g.map_open = (uint8_t)(k % 7 == 0); g.dialogue = (uint8_t)(k % 5 == 0 ? 2 + r : 0); g.dialogue_t = 200;
   game_render(&g, fb);
  }
 }
 for(i = 0; i < 32; i++) assert(fb[ARELIA_RW * ARELIA_RH + i] == 0x5a);
 /* Text is clipped at the frame's edges. */
 r3d_text(fb, -20, -5, "Edge", 1, 4); r3d_text(fb, 300, 190, "Edge of the frame", 1, 4);
 for(i = 0; i < 32; i++) assert(fb[ARELIA_RW * ARELIA_RH + i] == 0x5a);
 assert(sizeof(AreliaEntity) == 16 && sizeof(AreliaGame) == 276);
 puts("Level, topography and renderer regression test passed");
 return 0;
}
