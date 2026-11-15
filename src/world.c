/* District maps and entity spawns of Pompeii (original level design laid out
 * on the real plan of the city; see world.h for the route). */
#include "world.h"

const char world_maps[WORLD_ROOMS][WORLD_H][WORLD_W + 1] = {
 { /* 0: the Amphitheatre (Regio II): the empty arena, its west gate, and the
      Large Palaestra with its plane trees and swimming pool. Exit west. */
  "################","#t.t.t.#########","#......###bbb###","#.t.t..##brrrb##","#......#brrrrrb#",
  "#o.o.o.#brrrrrb#","#......#brrrrrb#","#.~~~~.#brrrrrb#","#.~~~~.#brrrrrb#","#......#.rrrrrb#",
  "D........rrrrr.S","#......#.rrrrrb#","#.~~~~.#brrrrrb#","#.~~~~.#brrrrrb#","#......#brrrrrb#",
  "#o.o.o.#brrrrrb#","#......#brrrrrb#","#.t.t..##brrrb##","#t.t.t.###bbb###","################"},
 { /* 1: Via dell'Abbondanza (Regio I and IX): bakeries and millstones to the
      north, the street with its fountains, a fullery and a thermopolium to
      the south. Enter from the east, exit west. */
  "################","#aa.#k..k#..aa.#","#...#....#.....#","#bb.#.k..#.bbb.#","#...#....#.....#",
  "#...#....#..a..#","##.###.####.####","#..............#","#.f............#","D..............S",
  "#..............#","#...........f..#","#..............#","####.####.###.##","#~~.#....#.....#",
  "#~~.#.bb.#..a..#","#...#....#.bbb.#","#.~~#.aa.#.....#","#.~~#....#a..aa#","################"},
 { /* 2: the Stabian Baths (Regio VII) at the crossing of Via dell'Abbondanza
      and Via Stabiana: the bath halls, the palaestra and its pool. Enter
      from the east, exit north up Via Stabiana. */
  "#############D##","#~~..#.....#...#","#~~..#.b.b.#...#","#....#.....#...#","###.###.####...#",
  "#o..o.o..o.#...#","#..........#.f.#","#o.~~~~~..o#...#","#..~~~~~...#...#","#o.......t.....#",
  "#..........#...#","#o..o.o..o.#...#","#####.######...#","#..............#","#.a.........f..#",
  "#..............S","#..............#","#.bb..bb..bb...#","#..............#","################"},
 { /* 3: the Castellum Aquae at Porta Vesuvio (Regio VI), the highest point of
      the city: the water tower's channels, bridges and the Sibyl's island.
      Enter from the south, exit west along the walls. */
  "################","D..............#","#.~~~~~~=~~~~~.#","#.~..........~.#","#.~.oo....oo.~.#",
  "#.=....mm....=.#","#.~.oo....oo.~.#","#.~..........~.#","#.~~~~~~=~~~~~.#","#..............#",
  "####.######.####","#..............#","#.~~~~.~~.~~~~.#","#.~..~.~~.~..~.#","#.~..~.....~.~.#",
  "#..............#","##.##########.##","#..............#","#..............#","#######S########"},
 { /* 4: the House of the Vettii (Regio VI): garden, atrium with impluvium,
      painted rooms. Enter from the east, exit south toward the Forum. */
  "################","#ggggggg.gggggg#","#go.o.o...o.o.gS","#ggggggg.gggggg#","#ggggggg.gggggg#",
  "####.###.###.###","#..............#","#.o..o....o..o.#","#.....~~~~.....#","#.....~~~~.....#",
  "#.o..o....o..o.#","#..............#","###.############","#mmm#mmmmmm#mmm#","#mmm#mmmmmm#mmm#",
  "#mmmmmmmmmmmmmm#","#mmm#mmmmmm#mmm#","######mmmm######","#.....mmmm.....#","#######D########"},
 { /* 5: the House of the Faun (Regio VI): entered from the north through the
      great peristyle garden, then the exedra of the battle mosaic, the Ionic
      peristyle with its fountain and the atrium where the bronze dancing faun
      stands in the impluvium. Exit south onto Via della Fortuna. */
  "#######S########","#o..o..g..o..o.#","#.gggggggggggg.#","#.gtggg.gggggt.#","#.gggggggggggg.#",
  "#o..o..g..o..o.#","######.mm.######","#mmmm#.mm.#mmmm#","#mmmm#....#mmmm#","###.##....##.###",
  "#o.o.o.o.o.o.o.#","#..............#","#o.....f......o#","#..............#","#o.o.o.o.o.o.o.#",
  "######.##.######","#mm#........#mm#","#mm#..~b~...#mm#","#mm#........#mm#","#######D########"},
 { /* 6: the Forum (Regio VII): colonnades, the statue base, the mosaic and
      the market stalls. Enter from the north, exit west down Via Marina. */
  "#######S########","#..............#","#.o.o.o..o.o.o.#","#..............#","##............##",
  "#o.....bb.....o#","#......bb......#","#o............o#","#..............#","#o....mmmm....o#",
  "D.....mmmm.....#","#o....mmmm....o#","#..............#","#o............o#","##............##",
  "#..............#","#.bb........bb.#","#.bb........bb.#","#..............#","################"},
 { /* 7: Porta Marina (Regio VII-VIII): Via Marina between the portico of the
      Temple of Apollo (north) and the terrace of the Temple of Venus (south),
      down to the vaulted gate in the west wall, which the Sibyl's seal holds
      shut. Enter from the east; exit west, out of the city. */
  "################","####o.o.o.o.o.o#","####...........#","####o...bbb...o#","####....bbb....#",
  "####o.........o#","####...........#","####o.o.o##.o.o#","####...........#","####......f....#",
  "D..............S","####...........#","####o.o.o.o.o.o#","####...........#","####.o.o.o.o.o.#",
  "####...........#","####.bb..a..bb.#","####...........#","####t.t.t.t.t.t#","################"},
 { /* 8: the Suburban Baths, outside the walls under Porta Marina: the
      changing rooms, the heated swimming pool, the bath halls and the terrace
      garden over the plain. Enter from the gate ramp (east); exit west
      toward the shore. */
  "################","#.....#~~~~#...#","#.o.o.#~~~~#.a.#","#.....#....#...#","##.####.##.##.##",
  "#..............#","#.o..o..o..o...#","#......~~~.....#","#......~~~.....#","#.o..o..o..o...#",
  "D..............S","#..............#","####.######.####","#gggggggggggggg#","#g.t.g.t.g.t.gg#",
  "#gggggggggggggg#","#.b..b..b..b..b#","#..............#","#..............#","################"},
 { /* 9: the shore of AD 79 at the mouth of the Sarno, about 1 km west-south-
      west of Porta Marina: dune pines, the river port's warehouses, the pier
      and the boats; the river runs out to sea along the south, with a
      bridge. Enter from the east; the boats wait to the west. */
  "~~~~~~..ttt..tt#","~~~~~.........t#","~~~~~..bb..bb..#","~~~~~..bb..bb..#","~~~~~.........t#",
  "~~~~~..........#","~~~~~..a..a....#","~~~~~..........#","~~~~~.......t..#","~~~~~..........#",
  "=====..........S","~~~~~..........#","~~~~~..t....t..#","~~~~~~.........#","~~~~~~~~~=~~~~~~",
  "~~~~~~~~~=~~~~~~","~~~~~~~.......t#","~~~~~~~..t.....#","~~~~~~~~.......#","~~~~~~~~~~~~~~~#"}
};

/* Spawns in half cells. CITIZEN param: index of the rubble that traps them
 * (255: free). DOOR param 1: needs a bronze key. */
const WorldSpawn world_spawns[WORLD_ROOMS][WORLD_MAX_ENT] = {
 {{E_DOOR,1,21,1},{E_KEY,23,9,0},{E_CITIZEN,7,19,255},{E_LOOTER,21,29,3},{E_LOOTER,9,13,3}},
 {{E_DOOR,1,19,1},{E_KEY,13,9,0},{E_RUBBLE,27,27,0},{E_CITIZEN,23,29,2},{E_LOOTER,15,17,3},{E_LOOTER,7,23,3}},
 {{E_RUBBLE,7,9,0},{E_CITIZEN,5,7,0},{E_LOOTER,13,19,3},{E_LOOTER,25,9,3}},
 {{E_ALTAR,15,11,0},{E_RUBBLE,25,29,0},{E_CITIZEN,23,27,1},{E_LOOTER,11,35,3},{E_LOOTER,25,23,4}},
 {{E_DOOR,15,39,1},{E_RUBBLE,23,31,0},{E_CITIZEN,27,27,1},{E_KEY,5,3,0},{E_LOOTER,7,19,3},{E_LOOTER,25,17,3}},
 {{E_RUBBLE,15,17,0},{E_CITIZEN,15,15,0},{E_LOOTER,7,23,3},{E_LOOTER,25,5,3}},
 {{E_DOOR,1,21,1},{E_KEY,27,37,0},{E_RUBBLE,7,25,0},{E_CITIZEN,5,25,2},{E_LOOTER,11,15,3},{E_LOOTER,21,9,4}},
 {{E_SEAL,5,21,0},{E_RUBBLE,17,33,0},{E_CITIZEN,17,35,1},{E_LOOTER,27,9,4},{E_LOOTER,25,27,4}},
 {{E_RUBBLE,27,9,0},{E_CITIZEN,27,7,0},{E_LOOTER,9,11,4},{E_LOOTER,21,27,4}},
 {{E_BOAT,5,17,0},{E_RUBBLE,23,35,0},{E_CITIZEN,25,37,1},{E_LOOTER,17,9,4},{E_LOOTER,23,25,4}}
};

const char world_room_names[WORLD_ROOMS][24] = {"THE AMPHITHEATRE", "VIA DELL'ABBONDANZA", "STABIAN BATHS",
 "CASTELLUM AQUAE", "HOUSE OF THE VETTII", "HOUSE OF THE FAUN", "THE FORUM", "PORTA MARINA", "SUBURBAN BATHS",
 "THE SARNO SHORE"};
const char world_room_regio[WORLD_ROOMS][24] = {"REGIO II - HORA VII", "REGIO I - HORA VIII", "REGIO VII - HORA VIII",
 "REGIO VI - HORA IX", "REGIO VI - HORA X", "REGIO VI - HORA X", "REGIO VII - HORA XI", "REGIO VIII - HORA XII",
 "EXTRA MUROS - VESPERA", "AD SARNUM - PRIMA FAX"};
const char world_citizen_names[WORLD_ROOMS][12] = {"MARCUS", "ASELLINA", "FELIX", "SEXTUS", "FLAVIA", "AULUS",
 "PRISCUS", "TULLIA", "NONIA", "SABINUS"};

/* The plan, in 10 m units (x east, y south) from a frame whose north-west
 * corner lies at about 40.7547 N, 14.4699 E. The districts were placed from
 * the coordinates of their buildings (the House of the Vettii at 40.7521 N,
 * 14.4846 E; the House of the Faun at 40.7513 N, 14.4846 E; the Amphitheatre
 * at 40.7513 N, 14.4950 E; the Temple of Apollo at 40.7492 N, 14.4844 E; the
 * Suburban Baths at 40.7486 N, 14.4828 E; the Villa of the Mysteries at
 * 40.7537 N, 14.4774 E). The city stands on a lava spur about 40 m above the
 * sea that falls steeply to the south and west; the shoreline of AD 79 is
 * drawn about 1 km west-south-west of Porta Marina, near the mouth of the
 * Sarno, after the geoarchaeological reconstructions (which disagree on the
 * details of the river mouth and the harbour). */
const uint8_t world_plan_xy[WORLD_ROOMS][2] = {{211, 38}, {180, 49}, {150, 55}, {147, 14}, {124, 29}, {124, 36},
 {126, 65}, {116, 67}, {104, 68}, {24, 99}};
const uint8_t world_plan_walls[WORLD_PLAN_POINTS][2] = {
 {98, 19}, {123, 13}, {147, 10}, {175, 17}, {200, 23}, {213, 33}, {218, 45}, {205, 55}, {185, 67}, {157, 81},
 {141, 78}, {129, 77}, {112, 69}, {107, 55}, {102, 37}};
const uint8_t world_plan_plateau[WORLD_PLAN_POINTS][2] = {
 {93, 16}, {119, 9}, {146, 4}, {179, 12}, {205, 20}, {219, 32}, {224, 45}, {211, 56}, {190, 70}, {157, 87},
 {139, 84}, {125, 82}, {107, 72}, {101, 56}, {96, 36}};
const uint8_t world_plan_coast[WORLD_COAST_POINTS][2] = {{0, 85}, {7, 92}, {14, 100}, {21, 108}, {28, 116}, {35, 124}, {40, 130}};
const uint8_t world_plan_sarno[WORLD_SARNO_POINTS][2] = {{225, 109}, {200, 104}, {178, 109}, {156, 105}, {130, 111},
 {100, 115}, {70, 116}, {42, 111}, {19, 106}};
const uint8_t world_plan_streets[WORLD_STREETS][4] = {
 {128, 67, 213, 33},   /* Via dell'Abbondanza, Forum to Porta Sarno */
 {147, 10, 157, 81},   /* Via del Vesuvio and Via Stabiana */
 {108, 45, 175, 17},   /* Via della Fortuna and Via di Nola */
 {98, 19, 63, 11},     /* Via dei Sepolcri, out to the Villa of the Mysteries */
 {98, 19, 118, 55},    /* Via Consolare, Porta Ercolano to the Forum */
 {185, 67, 225, 87},   /* the road to Nuceria */
 {157, 81, 160, 106}}; /* the road from Porta Stabia to the river */
const uint8_t world_plan_gates[WORLD_GATES][2] = {{98, 19}, {147, 10}, {175, 17}, {213, 33}, {185, 67}, {157, 81}, {112, 69}};
const uint8_t world_plan_villa[2] = {63, 11};
const uint8_t world_plan_vesuvius[2] = {131, 0};

char world_cell(unsigned room, int cx, int cz){
 if(room >= WORLD_ROOMS || cx < 0 || cz < 0 || cx >= WORLD_W || cz >= WORLD_H) return T_WALL;
 return world_maps[room][cz][cx];
}

int world_find(unsigned room, char t, int *cx, int *cz){
 int x, z;
 for(z = 0; z < WORLD_H; z++) for(x = 0; x < WORLD_W; x++)
  if(world_cell(room, x, z) == t){*cx = x; *cz = z; return 1;}
 return 0;
}

int world_edge_of(int cx, int cz){
 if(cz <= 0) return EDGE_NORTH;
 if(cz >= WORLD_H - 1) return EDGE_SOUTH;
 if(cx <= 0) return EDGE_WEST;
 return EDGE_EAST;
}

int world_solid(unsigned room, int32_t x, int32_t z){
 int cx, cz; char t;
 if(x < 0 || z < 0) return 1;
 cx = (int)(x >> 8); cz = (int)(z >> 8);
 t = world_cell(room, cx, cz);
 switch(t){
  case T_WALL: case T_WATER: case T_LOW: case T_AMPHORA: case T_FOUNTAIN: return 1;
  case T_COLUMN: case T_TREE: case T_MILL: {int fx = (int)(x & 255) - 128, fz = (int)(z & 255) - 128;
   return fx > -72 && fx < 72 && fz > -72 && fz < 72;}
  case T_SOUTH: return room == 0;
  default: return 0;
 }
}
