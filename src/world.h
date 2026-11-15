#ifndef ARELIA_WORLD_H
#define ARELIA_WORLD_H
/* The ten districts of Pompeii and its shore: 16x20 cell maps and the
 * entities that live in them. Data only; no pointers (portable cartridges
 * carry no relocations).
 *
 * The districts follow the real plan of the city, with one shared north
 * (row 0 is north, column 0 is west): Vesuvius stands 8 km to the
 * north-north-west and the sea of AD 79 lay about 1 km west-south-west of
 * Porta Marina. Drusilia's route runs from the Amphitheatre (Regio II, east)
 * west along Via dell'Abbondanza to the Stabian Baths, north up Via Stabiana
 * to the Castellum Aquae at Porta Vesuvio, west into Regio VI to the House of
 * the Vettii, south past the House of the Faun to the Forum, west down Via
 * Marina through Porta Marina, past the Suburban Baths under the walls and
 * across the coastal plain to the shore at the mouth of the Sarno. Each
 * district's exits sit on the edge that faces its neighbour. */
#include <stdint.h>

#define WORLD_W 16
#define WORLD_H 20
#define WORLD_ROOMS 10
#define WORLD_LAST (WORLD_ROOMS - 1)
#define WORLD_ALTAR_ROOM 3       /* the Castellum Aquae: where the Sibyl's call is learned */
#define WORLD_FORUM_ROOM 6       /* the Forum: the title screen orbits it */
#define WORLD_SEAL_ROOM 7        /* Porta Marina: the Sibyl's seal holds the gate shut */
#define WORLD_WALLED_ROOMS 8     /* districts 0..7 lie inside the walls; 8 and 9 outside */
#define WORLD_MAX_ENT 10
#define CELL 256                 /* Q8: one cell is one world unit */

/* Map cells. */
#define T_FLOOR '.'
#define T_WALL '#'
#define T_COLUMN 'o'
#define T_WATER '~'
#define T_BRIDGE '='             /* bridge or pier */
#define T_GRASS 'g'
#define T_MOSAIC 'm'
#define T_SAND 'r'               /* the arena floor */
#define T_LOW 'b'                /* low block: seats, counters, tombs, statue bases */
#define T_TREE 't'               /* plane tree, cypress or pine */
#define T_AMPHORA 'a'            /* a stack of amphorae */
#define T_FOUNTAIN 'f'           /* street fountain */
#define T_MILL 'k'               /* a baker's lava millstone */
#define T_DOOR 'D'               /* exit to the next district, on the edge that faces it */
#define T_SOUTH 'S'              /* exit back to the previous district (closed in the first) */

/* Edges of a map, for exits. */
enum { EDGE_NORTH, EDGE_EAST, EDGE_SOUTH, EDGE_WEST };

/* Entity types. */
enum { E_NONE, E_LOOTER, E_CITIZEN, E_RUBBLE, E_KEY, E_DOOR, E_ALTAR, E_SEAL, E_BOAT, E_LIFE };

typedef struct { uint8_t type, x2, z2, param; } WorldSpawn;  /* x2,z2 in half cells */

extern const char world_maps[WORLD_ROOMS][WORLD_H][WORLD_W + 1];
extern const WorldSpawn world_spawns[WORLD_ROOMS][WORLD_MAX_ENT];
extern const char world_room_names[WORLD_ROOMS][24];
extern const char world_room_regio[WORLD_ROOMS][24];
extern const char world_citizen_names[WORLD_ROOMS][12];
/* The plan of Pompeii and its coastal plain in 10 m units: x east, y south,
 * origin 850 m west and 200 m north of the Temple of Apollo's meridian frame
 * (see world.c). WORLD_PLAN_W x WORLD_PLAN_H covers the walls, the Villa of
 * the Mysteries, the Sarno and the shore of AD 79. */
#define WORLD_PLAN_W 225
#define WORLD_PLAN_H 130
extern const uint8_t world_plan_xy[WORLD_ROOMS][2];      /* each district on the plan */
#define WORLD_PLAN_POINTS 15
extern const uint8_t world_plan_walls[WORLD_PLAN_POINTS][2];
extern const uint8_t world_plan_plateau[WORLD_PLAN_POINTS][2];   /* the lava spur under the walls */
#define WORLD_COAST_POINTS 7
extern const uint8_t world_plan_coast[WORLD_COAST_POINTS][2];    /* the shoreline of AD 79, north to south */
#define WORLD_SARNO_POINTS 9
extern const uint8_t world_plan_sarno[WORLD_SARNO_POINTS][2];    /* the Sarno, east to its mouth */
#define WORLD_STREETS 7
extern const uint8_t world_plan_streets[WORLD_STREETS][4];       /* main streets and roads, x0 y0 x1 y1 */
#define WORLD_GATES 7
extern const uint8_t world_plan_gates[WORLD_GATES][2];           /* the city gates */
extern const uint8_t world_plan_villa[2];                        /* the Villa of the Mysteries */
extern const uint8_t world_plan_vesuvius[2];                     /* on the frame's edge, toward the summit */

char world_cell(unsigned room, int cx, int cz);
/* Static collision of the map at a Q8 point (walls, water, columns, blocks). */
int world_solid(unsigned room, int32_t x, int32_t z);
/* Find the cell holding tile t (D or S) in a room; returns 0 when absent. */
int world_find(unsigned room, char t, int *cx, int *cz);
/* Edge of the map a border cell lies on. */
int world_edge_of(int cx, int cz);
#endif
