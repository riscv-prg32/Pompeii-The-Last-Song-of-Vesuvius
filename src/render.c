/* Scene renderer: sky, horizon and Vesuvius, perspective floor, extruded and
 * turned architecture, props, low-poly characters, and the interface, all
 * drawn at the native 320x200. Original art; all geometry is data or code in
 * this file. */
#include "game.h"
#include "r3d.h"

/* Palette layout: material * 16 + light * 4 + fog. Material 0 is the sky
 * gradient (16 shades); material 15 holds fixed interface colours. Entries
 * with fog 0 never change with the eruption, so the interface also uses them
 * as extra fixed shades (FIX). */
enum { M_SKY, M_TRAV, M_RED, M_OCHRE, M_TERRA, M_BASALT, M_MARBLE, M_WATER, M_GREEN, M_SKIN,
       M_TEAL, M_HAIR, M_LOOTER, M_BRONZE, M_ASH, M_UI, M_CLOTH = 99 };
enum { UI_BLACK = 240, UI_WHITE, UI_GOLD, UI_RED, UI_PANEL, UI_BORDER, UI_TEXT, UI_GREEN, UI_BLUE,
       UI_ORANGE, UI_LAVA, UI_GREY, UI_SHADOW, UI_AMPHORA, UI_EMPTY, UI_CYAN };

#define WALL_H 410
#define VESUVIUS_YAW 938
#define C(m, l, f) ((uint8_t)((m) * 16 + (l) * 4 + (f)))
#define FIX(m, l) C(m, l, 0)

static const uint32_t base_rgb[15] = {0, 0xe2d2ae, 0xa8362c, 0xd8a242, 0xb5653d, 0x5d5853, 0xf1ece0, 0x3f86a2,
                                      0x638f3e, 0xdca37c, 0x2f938a, 0x4b301f, 0x74405e, 0xcf952f, 0x8c8781};
static const uint32_t ui_rgb[16] = {0x100e12, 0xfaf6eb, 0xf0c446, 0xd23a2a, 0x1e1a22, 0x9a7a4c, 0xe6dcc8, 0x6ec85a,
                                    0x5a96e6, 0xff8c28, 0xff5a1e, 0x78736e, 0x1a1614, 0xbe643c, 0x503c32, 0x78dcdc};
/* Key frames of the afternoon: clear, hazy, ash-grey, dusk under the plume, night of fire. */
static const uint32_t fog_rgb[5] = {0xd6c4a0, 0xc8aa8c, 0xaa8c78, 0x7a645f, 0x5a3c37};
static const uint32_t zenith_rgb[5] = {0x6e96be, 0x7a8cae, 0x6a6478, 0x3c2d32, 0x28141a};
static const uint32_t horizon_rgb[5] = {0xe6d7b4, 0xe0c39a, 0xc89c78, 0xaa6e50, 0xc8502a};

static uint32_t mix(uint32_t a, uint32_t b, int t){ /* t in 0..256 */
 uint32_t r = 0; int s;
 for(s = 0; s < 24; s += 8){int ca = (int)((a >> s) & 255), cb = (int)((b >> s) & 255); r |= (uint32_t)(ca + ((cb - ca) * t >> 8)) << s;}
 return r;
}
/* Phase 0..ARELIA_ROOMS mapped onto the five key frames. */
static uint32_t keyed(const uint32_t *k, int phase){
 int q = phase * 4 * 256 / ARELIA_ROOMS, i = q >> 8;
 return i >= 4 ? k[4] : mix(k[i], k[i + 1], q & 255);
}
/* Eruption intensity 0..256 (256: the ending). */
static int eruption(const AreliaGame *g){int p = g->palette_phase > ARELIA_ROOMS ? ARELIA_ROOMS : g->palette_phase; return p * 256 / ARELIA_ROOMS;}

void game_palette(const AreliaGame *g, uint32_t rgb[256]){
 static const int lightf[4] = {120, 170, 215, 256}, fogf[4] = {0, 80, 150, 210};
 int m, l, f, i, ph = g->palette_phase > ARELIA_ROOMS ? ARELIA_ROOMS : g->palette_phase;
 uint32_t zen = keyed(zenith_rgb, ph), hor = keyed(horizon_rgb, ph), fog = keyed(fog_rgb, ph);
 for(i = 0; i < 16; i++) rgb[i] = mix(zen, hor, i * 256 / 15);
 for(m = 1; m < 15; m++) for(l = 0; l < 4; l++) for(f = 0; f < 4; f++)
  rgb[m * 16 + l * 4 + f] = mix(mix(0, base_rgb[m], lightf[l]), fog, fogf[f]);
 for(i = 0; i < 16; i++) rgb[240 + i] = ui_rgb[i];
}

/* ------------------------------------------------------------ helpers */
static R3Camera cam;
static int fog_of(int32_t z){return z < 900 ? 0 : z < 1500 ? 1 : z < 2300 ? 2 : 3;}
static uint32_t hash2(int32_t a, int32_t b){uint32_t h = (uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u; h ^= h >> 13; h *= 2654435761u; return h ^ (h >> 16);}
/* Sun from the south-west, as in the afternoon: light level of a horizontal normal (Q14). */
static int sun_light(int32_t nx, int32_t nz){int32_t sun = (-nx * 8 + nz * 14) >> 4; return sun > 9000 ? 3 : sun > 0 ? 2 : sun > -9000 ? 1 : 0;}

static void quad(uint8_t *fb, const int32_t *w, uint8_t color){
 R3Vec p[4]; int i;
 for(i = 0; i < 4; i++) p[i] = r3d_to_camera(&cam, w[i * 3], w[i * 3 + 1], w[i * 3 + 2]);
 r3d_poly(fb, p, 4, color);
}
/* A vertical rectangle on the segment (ax,az)-(bx,bz), from height ya to yb,
 * shrunk by inset along the segment. */
static void wall_rect(uint8_t *fb, int32_t ax, int32_t az, int32_t bx, int32_t bz, int32_t ya, int32_t yb, int32_t inset, uint8_t c){
 int32_t ux = bx > ax ? inset : bx < ax ? -inset : 0, uz = bz > az ? inset : bz < az ? -inset : 0;
 int32_t q[12] = {ax + ux, ya, az + uz, bx - ux, ya, bz - uz, bx - ux, yb, bz - uz, ax + ux, yb, az + uz};
 quad(fb, q, c);
}

/* Wall decoration of a face (near walls only): Pompeian painted panels, a
 * cornice line, or a shop opening with its wooden shutters. */
enum { DECO_NONE, DECO_PANEL, DECO_SHOP };
static int deco_kind, deco_mat, deco_seed;

/* Axis-aligned box; materials for top and sides, optional lower band. */
static void aabb(uint8_t *fb, int32_t x0, int32_t y0, int32_t z0, int32_t x1, int32_t y1, int32_t z1,
                 int top, int side, int band, int32_t band_h, unsigned skip){
 int fog = fog_of(r3d_to_camera(&cam, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2).z);
 int32_t v[12]; int k;
 if(cam.y > y1 && top >= 0){int32_t t[12] = {x0, y1, z0, x1, y1, z0, x1, y1, z1, x0, y1, z1}; quad(fb, t, C(top, 3, fog));}
 for(k = 0; k < 4; k++){
  int light; int32_t ya = y0, yb = y1;
  if(skip & (1u << k)) continue;
  switch(k){
   case 0: if(cam.z >= z0) continue; light = 0; v[0]=x1;v[2]=z0; v[3]=x0;v[5]=z0; break;           /* north */
   case 1: if(cam.z <= z1) continue; light = 3; v[0]=x0;v[2]=z1; v[3]=x1;v[5]=z1; break;           /* south */
   case 2: if(cam.x <= x1) continue; light = 1; v[0]=x1;v[2]=z1; v[3]=x1;v[5]=z0; break;           /* east */
   default: if(cam.x >= x0) continue; light = 2; v[0]=x0;v[2]=z0; v[3]=x0;v[5]=z1; break;          /* west */
  }
  if(band >= 0 && band_h > y0 && band_h < y1){
   int32_t q[12] = {v[0], y0, v[2], v[3], y0, v[5], v[3], band_h, v[5], v[0], band_h, v[2]};
   quad(fb, q, C(band, light, fog)); ya = band_h;
  }
  {int32_t q[12] = {v[0], ya, v[2], v[3], ya, v[5], v[3], yb, v[5], v[0], yb, v[2]}; quad(fb, q, C(side, light, fog));}
  if(deco_kind && fog < 2 && y1 - y0 > 300){
   int s = (deco_seed + k) & 7;
   if(deco_kind == DECO_SHOP && s < 3){
    /* A shop front: a dark opening behind wooden shutters, with a sign. */
    wall_rect(fb, v[0], v[2], v[3], v[5], 0, 300, 36, C(M_BASALT, 0, fog));
    wall_rect(fb, v[0], v[2], v[3], v[5], 0, 290, 96, C(M_HAIR, light > 1 ? 2 : 1, fog));
    wall_rect(fb, v[0], v[2], v[3], v[5], 320, 352, 60, C(M_RED, light, fog));
   } else {
    wall_rect(fb, v[0], v[2], v[3], v[5], band_h + 40, 330, 34, C(M_BASALT, 0, fog));
    wall_rect(fb, v[0], v[2], v[3], v[5], band_h + 48, 322, 42, C(deco_mat, light, fog));
    if(s & 1) wall_rect(fb, v[0], v[2], v[3], v[5], 210, 260, 112, C(s & 2 ? M_GREEN : M_OCHRE, light, fog));
   }
   wall_rect(fb, v[0], v[2], v[3], v[5], y1 - 36, y1 - 22, 0, C(band >= 0 ? band : side, light > 0 ? light - 1 : 0, fog));
  }
 }
}

/* Turned shape: an n-sided frustum around (cx, cz) from radius r0 at y0 to
 * r1 at y1, lit by the afternoon sun, with a cap when seen from above. */
static void frustum(uint8_t *fb, int32_t cx, int32_t cz, int32_t r0, int32_t y0, int32_t r1, int32_t y1, int sides, int mat, int fog){
 int k, step = 1024 / sides;
 R3Vec cap[8];
 for(k = 0; k < sides; k++){
  int a0 = k * step + step / 2, a1 = a0 + step, am = a0 + step / 2;
  int32_t s0 = r3d_sin(a0), c0 = r3d_cos(a0), s1 = r3d_sin(a1), c1 = r3d_cos(a1), nx = r3d_sin(am), nz = -r3d_cos(am);
  int32_t mx = cx + (nx * ((r0 + r1) / 2) >> 14), mz = cz + (nz * ((r0 + r1) / 2) >> 14);
  R3Vec p[4];
  if(((cam.x - mx) >> 2) * (nx >> 6) + ((cam.z - mz) >> 2) * (nz >> 6) <= 0) continue;
  p[0] = r3d_to_camera(&cam, cx + (s0 * r0 >> 14), y0, cz - (c0 * r0 >> 14));
  p[1] = r3d_to_camera(&cam, cx + (s1 * r0 >> 14), y0, cz - (c1 * r0 >> 14));
  p[2] = r3d_to_camera(&cam, cx + (s1 * r1 >> 14), y1, cz - (c1 * r1 >> 14));
  p[3] = r3d_to_camera(&cam, cx + (s0 * r1 >> 14), y1, cz - (c0 * r1 >> 14));
  r3d_poly(fb, p, 4, mat >= 240 ? (uint8_t)mat : C(mat, sun_light(nx, nz), fog));
 }
 if(cam.y > y1 && r1 > 0 && sides <= 8 && mat < 240){
  for(k = 0; k < sides; k++){int a = k * step + step / 2; cap[k] = r3d_to_camera(&cam, cx + (r3d_sin(a) * r1 >> 14), y1, cz - (r3d_cos(a) * r1 >> 14));}
  r3d_poly(fb, cap, sides, C(mat, 3, fog));
 }
}

/* A flat disc on the ground plane (water in a basin, holes in a counter). */
static void flat_disc(uint8_t *fb, int32_t cx, int32_t y, int32_t cz, int32_t r, uint8_t c){
 R3Vec p[8]; int k;
 if(cam.y <= y) return;
 for(k = 0; k < 8; k++){int a = k * 128 + 64; p[k] = r3d_to_camera(&cam, cx + (r3d_sin(a) * r >> 14), y, cz - (r3d_cos(a) * r >> 14));}
 r3d_poly(fb, p, 8, c);
}

/* Rotated model part, Q7 model units (128 = one cell). */
typedef struct { uint8_t mat; int8_t cx, cy, cz; uint8_t hx, hy, hz, anim; } Part;
enum { A_NONE, A_LLEG, A_RLEG, A_LARM, A_RARM, A_WEAPON, A_HEAD };

static void part_box(uint8_t *fb, int32_t ox, int32_t oy, int32_t oz, int yaw, int32_t cx, int32_t cy, int32_t cz,
                     int32_t hx, int32_t hy, int32_t hz, uint8_t mat, int fog, int flash){
 /* Corners in world space: model axes right = (cos, sin), forward(-z local) = (sin, -cos). */
 int32_t s = r3d_sin(yaw), c = r3d_cos(yaw);
 static const int8_t fx[6] = {0, 0, 1, -1, 0, 0}, fy[6] = {1, -1, 0, 0, 0, 0}, fz[6] = {0, 0, 0, 0, 1, -1};
 int f;
 for(f = 0; f < 6; f++){
  int32_t nlx = fx[f], nly = fy[f], nlz = fz[f], nwx, nwz, fcx, fcy, fcz, wx, wz, dot; int light, i;
  int32_t ux, uy, uz, vx, vy, vz; R3Vec p[4];
  nwx = nlx * c - nlz * s; nwz = nlx * s + nlz * c;      /* Q14 world normal (horizontal part) */
  fcx = cx + nlx * hx; fcy = cy + nly * hy; fcz = cz + nlz * hz;
  wx = ox + ((fcx * c - fcz * s) >> 14) * 2; wz = oz + ((fcx * s + fcz * c) >> 14) * 2;
  dot = ((cam.x - wx) >> 2) * (nwx >> 4) + ((cam.y - (oy + fcy * 2)) >> 2) * (nly << 10) + ((cam.z - wz) >> 2) * (nwz >> 4);
  if(dot <= 0) continue;
  if(nly > 0) light = 3; else if(nly < 0) light = 0; else light = sun_light(nwx, nwz);
  /* Face spanned by two tangent axes. */
  if(nly){ux = hx; uy = 0; uz = 0; vx = 0; vy = 0; vz = hz;}
  else if(nlx){ux = 0; uy = 0; uz = hz; vx = 0; vy = hy; vz = 0;}
  else {ux = hx; uy = 0; uz = 0; vx = 0; vy = hy; vz = 0;}
  for(i = 0; i < 4; i++){
   int su = (i == 0 || i == 3) ? -1 : 1, sv = (i < 2) ? -1 : 1;
   int32_t lx = fcx + su * ux + sv * vx, ly = fcy + su * uy + sv * vy, lz = fcz + su * uz + sv * vz;
   p[i] = r3d_to_camera(&cam, ox + ((lx * c - lz * s) >> 14) * 2, oy + ly * 2, oz + ((lx * s + lz * c) >> 14) * 2);
  }
  r3d_poly(fb, p, 4, flash ? UI_WHITE : (mat == M_UI ? UI_ORANGE : C(mat, light, fog)));
 }
}

/* Drusilia and the citizens; the staff is the last part (players only). */
static const Part drusilia_parts[] = {
 {M_HAIR, -9, 3, -2, 6, 3, 8, A_LLEG}, {M_HAIR, 9, 3, -2, 6, 3, 8, A_RLEG},
 {M_SKIN, -9, 26, 0, 5, 22, 6, A_LLEG}, {M_SKIN, 9, 26, 0, 5, 22, 6, A_RLEG},
 {M_CLOTH, 0, 44, 0, 19, 8, 13, A_NONE}, {M_CLOTH, 0, 58, 0, 17, 9, 12, A_NONE}, {M_CLOTH, 0, 76, 0, 14, 11, 9, A_NONE},
 {M_BRONZE, 0, 66, 0, 15, 2, 10, A_NONE},
 {M_CLOTH, -19, 80, 0, 5, 6, 5, A_LARM}, {M_CLOTH, 19, 80, 0, 5, 6, 5, A_RARM},
 {M_SKIN, -19, 68, 0, 4, 13, 4, A_LARM}, {M_SKIN, 19, 68, 0, 4, 13, 4, A_RARM},
 {M_SKIN, 0, 88, 0, 5, 3, 5, A_HEAD},
 {M_SKIN, 0, 99, 0, 10, 10, 10, A_HEAD}, {M_HAIR, -4, 100, -10, 2, 2, 1, A_HEAD}, {M_HAIR, 4, 100, -10, 2, 2, 1, A_HEAD},
 {M_HAIR, 0, 107, 3, 11, 5, 10, A_HEAD}, {M_HAIR, 0, 100, 11, 10, 8, 3, A_HEAD}, {M_HAIR, 0, 108, 15, 5, 5, 4, A_HEAD},
 {M_HAIR, 24, 58, -4, 2, 34, 2, A_WEAPON}
};
#define DRUSILIA_N ((int)(sizeof(drusilia_parts) / sizeof(drusilia_parts[0])))
static const Part looter_parts[] = {
 {M_HAIR, -11, 4, -2, 7, 4, 9, A_LLEG}, {M_HAIR, 11, 4, -2, 7, 4, 9, A_RLEG},
 {M_ASH, -11, 28, 0, 6, 22, 7, A_LLEG}, {M_ASH, 11, 28, 0, 6, 22, 7, A_RLEG},
 {M_LOOTER, 0, 54, 0, 22, 10, 14, A_NONE}, {M_LOOTER, 0, 76, 0, 20, 14, 13, A_NONE},
 {M_HAIR, 0, 62, 0, 21, 3, 14, A_NONE},
 {M_SKIN, -25, 74, 0, 5, 17, 5, A_LARM}, {M_SKIN, 25, 74, 0, 5, 17, 5, A_RARM},
 {M_SKIN, 0, 104, 0, 11, 11, 11, A_HEAD}, {M_HAIR, 0, 96, -9, 9, 4, 3, A_HEAD},
 {M_LOOTER, 0, 114, 3, 13, 6, 13, A_HEAD}, {M_LOOTER, 0, 104, 12, 12, 11, 3, A_HEAD},
 {M_HAIR, 30, 62, -6, 4, 26, 4, A_WEAPON}, {M_HAIR, 30, 88, -6, 6, 6, 6, A_WEAPON}
};
static const Part rubble_parts[] = {
 {M_ASH, -24, 14, -10, 24, 14, 22, 0}, {M_TRAV, 20, 11, 10, 18, 11, 18, 0}, {M_ASH, 2, 36, 2, 16, 10, 16, 0},
 {M_TRAV, -12, 8, 26, 14, 8, 10, 0}, {M_RED, 26, 30, -14, 10, 8, 8, 0}, {M_HAIR, -6, 50, -4, 30, 3, 3, 0}
};
static const Part altar_parts[] = {
 {M_MARBLE, 0, 8, 0, 42, 8, 42, 0}, {M_MARBLE, 0, 40, 0, 22, 24, 22, 0}, {M_MARBLE, 0, 67, 0, 31, 4, 31, 0},
 {M_BRONZE, 0, 76, 0, 16, 5, 16, 0}, {M_UI, 0, 88, 0, 6, 8, 6, 0}
};
static const Part seal_parts[] = {
 {M_TRAV, 0, 76, 0, 64, 76, 22, 0}, {M_BASALT, 0, 150, 0, 66, 4, 24, 0}, {M_BRONZE, 0, 92, 23, 22, 22, 2, 0},
 {M_GREEN, 0, 92, 26, 8, 8, 2, 0}, {M_BRONZE, 0, 92, -23, 22, 22, 2, 0}, {M_GREEN, 0, 92, -26, 8, 8, 2, 0}
};
static const Part door_parts[] = {
 {M_TERRA, 0, 80, 0, 62, 80, 8, 0}, {M_HAIR, 0, 80, 0, 2, 80, 9, 0},
 {M_BRONZE, -30, 110, 9, 5, 5, 2, 0}, {M_BRONZE, 30, 110, 9, 5, 5, 2, 0},
 {M_BRONZE, -30, 50, 9, 5, 5, 2, 0}, {M_BRONZE, 30, 50, 9, 5, 5, 2, 0}, {M_BRONZE, 0, 80, 9, 6, 9, 2, 0},
 {M_BRONZE, -30, 110, -9, 5, 5, 2, 0}, {M_BRONZE, 30, 110, -9, 5, 5, 2, 0}
};
static const Part boat_parts[] = {
 {M_HAIR, 0, 14, 0, 40, 14, 110, 0}, {M_TERRA, 0, 30, 0, 44, 4, 114, 0}, {M_HAIR, 0, 36, -112, 8, 14, 8, 0},
 {M_HAIR, 0, 112, 0, 4, 82, 4, 0}, {M_MARBLE, 0, 128, 4, 54, 46, 2, 0}, {M_RED, 0, 128, 6, 54, 8, 2, 0},
 {M_HAIR, -50, 22, 30, 30, 2, 3, 0}, {M_HAIR, 50, 22, 30, 30, 2, 3, 0}
};
static const Part key_parts[] = {{M_BRONZE, 0, 0, 0, 3, 12, 3, 0}, {M_BRONZE, 0, 14, 0, 8, 6, 3, 0}, {M_BRONZE, 5, -10, 0, 5, 3, 3, 0}};
static const Part life_parts[] = {{M_TERRA, 0, 18, 0, 11, 15, 11, 0}, {M_TERRA, 0, 38, 0, 5, 6, 5, 0}, {M_TERRA, 8, 32, 0, 3, 6, 3, 0}};
#define NPARTS(a) ((int)(sizeof(a) / sizeof(a[0])))

static void draw_model(uint8_t *fb, const Part *parts, int n, int32_t ox, int32_t oy, int32_t oz, int yaw,
                       uint8_t cloth, int walk, int pose, int flash, int mono){
 /* pose: 0 idle/walk, 1 strike, 2 roll, 3 windup, 4 swing, 5 cheer, 6 play tibia, 7 fallen */
 int fog = fog_of(r3d_to_camera(&cam, ox, oy, oz).z), i;
 int32_t swing = r3d_sin(walk * 3) * 9 >> 14;
 int32_t squash = pose == 2 ? 2 : 1;
 for(i = 0; i < n; i++){
  const Part *p = &parts[i];
  int32_t cx = p->cx, cy = p->cy / squash, cz = p->cz, hx = p->hx, hy = p->hy / squash, hz = p->hz;
  uint8_t mat = p->mat == M_CLOTH ? cloth : p->mat;
  if(fog >= 2 && hx < 4 && hy < 4) continue;     /* far away: no eyes and studs */
  switch(p->anim){
   case A_LLEG: cz += swing; break;
   case A_RLEG: cz -= swing; break;
   case A_LARM: cz -= swing; if(pose == 5){cy += 40; cz = 0;} if(pose == 6){cy += 4; cz = -14; cx = -8;} break;
   case A_RARM: cz += swing; if(pose == 5){cy += 40; cz = 0;} if(pose == 6){cy += 4; cz = -14; cx = 8;}
    if(pose == 1 || pose == 4){cz = -16; cy += 6;} if(pose == 3){cy += 30;} break;
   case A_WEAPON:
    if(pose == 6){cx = 0; cy = 88; cz = -26; hx = 2; hy = 2; hz = 14; mat = M_BRONZE;}   /* the tibia, held to the lips */
    else if(pose == 1 || pose == 4){cy = 70; if(p->hy > 10){cz = -40; hy = 3; hz = 34;} else cz = -76;}   /* thrust */
    else if(pose == 3){cy = p->cy + 58; cz = 6;}
    else if(pose == 2 || pose == 7) continue;
    break;
   default: break;
  }
  if(pose == 7){int32_t t = cy; cy = hz + 2; cz = cz + t - 40; t = hy; hy = hz; hz = t;}    /* lying down */
  part_box(fb, ox, oy, oz, yaw, cx, cy, cz, hx, hy, hz, mono ? (uint8_t)mono : mat, fog, flash);
 }
}

static void blob_shadow(uint8_t *fb, int32_t x, int32_t z, int32_t r){
 static const int8_t ox[8] = {0, 7, 10, 7, 0, -7, -10, -7}, oz[8] = {-10, -7, 0, 7, 10, 7, 0, -7};
 R3Vec p[8]; int i;
 for(i = 0; i < 8; i++) p[i] = r3d_to_camera(&cam, x + ox[i] * r / 10, 3, z + oz[i] * r / 10);
 r3d_poly(fb, p, 8, UI_SHADOW);
}

/* ------------------------------------------------------------ sky, horizon and floor */
/* Screen column of a world yaw, or a value off screen when behind. */
static int yaw_column(int yaw){
 int diff = r3d_angle_diff(cam.yaw, yaw); int32_t c = r3d_cos(diff);
 if(diff <= -240 || diff >= 240 || c <= 0) return -10000;
 return R3D_W / 2 + (int)(R3D_FOCAL * r3d_sin(diff) / c);
}

static void sky(uint8_t *fb, const AreliaGame *g){
 int y, x, h = cam.horizon, sx, e = eruption(g);
 int top = h < R3D_H ? h : R3D_H;
 for(y = 0; y < top; y++){
  int s = 15 - (h - y) * 15 / 110; if(s < 0) s = 0;
  r3d_rect(fb, 0, y, R3D_W, 1, (uint8_t)s);
 }
 if(h <= 0) return;
 /* The hills around the plain: Monti Lattari to the south, the sea open to the west. */
 for(x = 0; x < R3D_W; x++){
  int a = (cam.yaw + ((x - R3D_W / 2) * 186 >> 8)) & R3D_ANGLE_MASK, ht, d;
  ht = 4 + (int)(r3d_sin(a * 3) * 2 >> 14) + (int)(r3d_sin(a * 7 + 90) * 2 >> 14);
  d = r3d_angle_diff(a, 470); if(d < 0) d = -d;
  if(d < 220) ht += (220 - d) * 16 / 220 + (int)(r3d_sin(a * 13) * 3 >> 14);
  d = r3d_angle_diff(a, 780); if(d < 0) d = -d;
  if(d < 110) ht = ht * d / 110;                                  /* the bay */
  if(ht > 0) r3d_rect(fb, x, h - ht, 1, ht, C(M_ASH, d < 110 ? 0 : 1, 3));
  if(d < 110 && ht < 2) r3d_rect(fb, x, h - 2, 1, 2, C(M_WATER, 2, 3));
 }
 sx = yaw_column(VESUVIUS_YAW);
 if(sx > -10000){
  int plume, base = h - 40;
  /* The mountain: one cone before the eruption, lit from the west. */
  for(x = sx - 150; x <= sx + 150; x++){
   int dx = x < sx ? sx - x : x - sx, ht = 46 - dx * 46 / 150;
   if(x < 0 || x >= R3D_W) continue;
   ht += (150 - dx) * (150 - dx) / 1600;                          /* concave slopes */
   if(dx < 16) ht = 50 + (dx > 8 ? 2 : -2);                      /* the summit's broken crater */
   if(ht <= 0) continue;
   r3d_rect(fb, x, h - ht, 1, ht, x < sx ? C(M_ASH, ((dx * 7) & 31) < 3 ? 1 : 2, 2) : C(M_ASH, ((dx * 5) & 31) < 3 ? 0 : 1, 2));
   if(dx > 100) r3d_rect(fb, x, h - ht + 1, 1, 2, C(M_GREEN, 1, 3));
  }
  base = h - 50;
  /* The plume rises from the crater and spreads like a pine tree. */
  plume = 24 + (e * 120 >> 8) + (g->mode == MODE_WON ? g->story / 3 : 0); if(plume > 190) plume = 190;
  for(y = 0; y < plume; y += 5){
   int w = 5 + y / 6 + (y > plume - 50 ? (y - (plume - 50)) * 3 / 2 : 0), wob = (int)(r3d_sin((int)g->ticks * 5 + y * 23) * 5 >> 14);
   int cy = base - y, shade = e > 150 ? 1 : 2;
   r3d_disc(fb, sx + wob, cy, w, C(M_ASH, shade - 1, 1));
   r3d_disc(fb, sx + wob - w / 4, cy - w / 5, w * 3 / 4, C(M_ASH, shade, 1));
  }
  if(e >= 140) for(y = 0; y < 10; y++)
   r3d_rect(fb, sx - 8 + (int)((g->ticks * 7 + (unsigned)y * 13) % 17), base + 2 - (int)((g->ticks * 3 + (unsigned)y * 11) % 24), 2, 2, y & 1 ? UI_LAVA : UI_ORANGE);
  if(e >= 200 && (g->ticks % 47) < 3){                            /* lightning in the ash */
   int lx = sx + 14 + (int)(g->ticks % 9);
   r3d_line(fb, lx, base - plume + 20, lx - 6, base - plume / 2, UI_WHITE);
   r3d_line(fb, lx - 6, base - plume / 2, lx + 2, base - 30, UI_WHITE);
  }
 }
}

/* Floors of the districts: the arena and palaestrae, the streets, the
 * temples and the Forum, the houses, the beach. */
enum { FL_EARTH, FL_BASALT, FL_TRAV, FL_COCCIO, FL_SAND };
static const uint8_t floor_kind[WORLD_ROOMS] = {FL_EARTH, FL_BASALT, FL_EARTH, FL_TRAV, FL_COCCIO, FL_COCCIO,
                                                FL_TRAV, FL_BASALT, FL_TRAV, FL_SAND};
static uint8_t floor_pixel(const AreliaGame *g, int32_t wx, int32_t wz, int fog){
 int cx = (int)(wx >> 8), cz = (int)(wz >> 8), fx = (int)(wx & 255), fz = (int)(wz & 255), near = fog < 2;
 char t;
 if(cx < 0 || cz < 0 || cx >= WORLD_W || cz >= WORLD_H)   /* the shore runs on: sea west and south, sand inland */
  t = g->room != WORLD_LAST ? T_WALL : cx < 5 || cz >= WORLD_H ? T_WATER : T_FLOOR;
 else t = world_maps[g->room][cz][cx];
 switch(t){
  case T_WATER:
   return C(M_WATER, (((fz + (fx >> 1) + (int)(g->ticks * 3)) & 63) < 6) ? 3 : near && ((fx * 3 + fz - (int)g->ticks * 2) & 127) < 4 ? 1 : 2, fog);
  case T_BRIDGE: return C(M_TERRA, (fx & 63) < 6 ? 0 : (hash2(cx, (int32_t)(wx >> 6)) & 3) ? 2 : 1, fog);
  case T_GRASS: return C(M_GREEN, near ? 1 + (int)(hash2((int32_t)(wx >> 6), (int32_t)(wz >> 6)) % 3) : 2, fog);
  case T_SAND: return C(M_OCHRE, near && (hash2((int32_t)(wx >> 5), (int32_t)(wz >> 5)) & 31) == 0 ? 2 : 3, fog);
  case T_MOSAIC: {
   int dx = fx > 127 ? fx - 128 : 127 - fx, dz = fz > 127 ? fz - 128 : 127 - fz, ring;
   if(fx < 14 || fz < 14 || fx > 241 || fz > 241) return C(M_BASALT, 0, fog);
   if(fx < 28 || fz < 28 || fx > 227 || fz > 227) return C(M_RED, 2, fog);
   if(!near) return C(M_MARBLE, 2, fog);
   ring = (dx + dz) >> 4;
   return ring & 1 ? C(M_MARBLE, 3, fog) : ring == 4 ? C(M_OCHRE, 2, fog) : C(M_BASALT, 1, fog);}
  default: break;
 }
 switch(floor_kind[g->room < WORLD_ROOMS ? g->room : 0]){
  case FL_EARTH: /* beaten earth of the palaestrae, travertine edges */
   if(near && ((fx & 127) < 5 || (fz & 127) < 5)) return C(M_OCHRE, 1, fog);
   return C(M_OCHRE, near ? 1 + (int)((hash2((int32_t)(wx >> 6), (int32_t)(wz >> 6)) >> 9) & 1) : 1, fog);
  case FL_COCCIO: /* cocciopesto: crushed terracotta set in mortar */
   return C(M_RED, near && (hash2((int32_t)(wx >> 5), (int32_t)(wz >> 5)) & 31) == 0 ? 3 : 1 + (int)((hash2((int32_t)(wx >> 7), (int32_t)(wz >> 7)) >> 9) & 1), fog);
  case FL_TRAV: { /* large travertine slabs in running bond */
   int32_t u = wx + ((wz >> 7) & 1) * 64;
   if(near && (((int)u & 127) < 4 || fz % 128 < 4)) return C(M_TRAV, 0, fog);
   return C(M_TRAV, 2 + (int)((hash2((int32_t)(u >> 7), (int32_t)(wz >> 7)) >> 9) & 1), fog);}
  case FL_SAND: /* the beach: pale sand with wind ripples and dark volcanic grains */
   if(near && (hash2((int32_t)(wx >> 4), (int32_t)(wz >> 4)) & 63) == 0) return C(M_BASALT, 1, fog);
   return C(M_TRAV, near && ((fz + (fx >> 2)) & 63) < 5 ? 2 : 3, fog);
  default: { /* the polygonal basalt of the streets */
   int32_t u = wx + ((wz >> 6) & 1) * 32 + (int32_t)(hash2((int32_t)(wz >> 6), 7) & 15);
   if(near && (((int)u & 63) < 4 || (fz & 63) < 4)) return C(M_BASALT, 0, fog);
   return C(M_BASALT, 1 + (int)((hash2((int32_t)(u >> 6), (int32_t)(wz >> 6)) >> 9) % 3), fog);}
 }
}

static void ground(uint8_t *fb, const AreliaGame *g){
 int sy, sx;
 for(sy = cam.horizon < 0 ? 0 : cam.horizon; sy < R3D_H; sy++){
  int32_t a = R3D_H * 8 - (sy * 16 + 8), ty = a * 1024 / R3D_FOCAL, y0, z0, fwd, right0, step, wx, wz, dwx, dwz;
  uint8_t *row = fb + sy * R3D_W; int fog;
  y0 = ((ty * cam.cp) >> 14) - cam.sp;
  z0 = cam.cp + ((ty * cam.sp) >> 14);
  if(y0 >= -40){r3d_rect(fb, 0, sy, R3D_W, 1, 15); continue;}
  fwd = cam.y * z0 / -y0;
  if(fwd > 3300){r3d_rect(fb, 0, sy, R3D_W, 1, C(g->room == WORLD_LAST ? M_WATER : M_BASALT, 2, 3)); continue;}
  fog = fog_of(fwd);
  step = (cam.y << 8) * (16384 / R3D_FOCAL) / -y0;                  /* Q16 world per pixel */
  right0 = (cam.y << 8) * ((8 - R3D_W * 8) * 1024 / R3D_FOCAL) / -y0;
  wx = (cam.x << 8) + ((right0 >> 8) * cam.cy >> 14 << 8) + ((fwd * cam.sy >> 14) << 8);
  wz = (cam.z << 8) + ((right0 >> 8) * cam.sy >> 14 << 8) - ((fwd * cam.cy >> 14) << 8);
  dwx = (step * (cam.cy >> 2)) >> 12; dwz = (step * (cam.sy >> 2)) >> 12;
  for(sx = 0; sx < R3D_W; sx++){row[sx] = floor_pixel(g, wx >> 8, wz >> 8, fog); wx += dwx; wz += dwz;}
 }
}

/* ------------------------------------------------------------ scene items */
typedef struct { int32_t key; uint8_t kind, a, b, pad; } Item;
enum { I_WALL, I_COLUMN, I_LOW, I_ENT, I_PLAYER, I_LAP, I_ARCH, I_PROP };
#define MAX_ITEMS 220
static Item items[MAX_ITEMS];

static void wall_cell(uint8_t *fb, const AreliaGame *g, int x, int z){
 static const int8_t nx[4] = {0, 0, 1, -1}, nz[4] = {-1, 1, 0, 0};
 static const uint8_t style[WORLD_ROOMS][5] = {   /* side, band, top, panel, decoration */
  {M_TRAV, M_RED, M_TERRA, M_OCHRE, DECO_PANEL}, {M_MARBLE, M_RED, M_TERRA, M_RED, DECO_SHOP},
  {M_TRAV, M_BASALT, M_TERRA, M_OCHRE, DECO_PANEL}, {M_TRAV, M_BASALT, M_GREEN, 0, DECO_NONE},
  {M_OCHRE, M_RED, M_TERRA, M_RED, DECO_PANEL}, {M_TRAV, M_RED, M_TERRA, M_OCHRE, DECO_PANEL},
  {M_TRAV, M_BASALT, M_TERRA, M_MARBLE, DECO_PANEL}, {M_TRAV, M_BASALT, M_TERRA, M_OCHRE, DECO_SHOP},
  {M_TRAV, M_RED, M_TERRA, M_TEAL, DECO_PANEL}, {M_MARBLE, M_ASH, M_ASH, 0, DECO_NONE}};
 const uint8_t *s = style[g->room < WORLD_ROOMS ? g->room : 0];
 unsigned skip = 0; int k;
 for(k = 0; k < 4; k++) if(world_cell(g->room, x + nx[k], z + nz[k]) == T_WALL) skip |= 1u << k;
 deco_kind = s[4]; deco_mat = s[3]; deco_seed = (int)(hash2(x, z) >> 5);
 aabb(fb, x * 256, 0, z * 256, x * 256 + 256, WALL_H, z * 256 + 256, s[2], s[0], s[1], 110, skip);
 deco_kind = DECO_NONE;
}

static void column_cell(uint8_t *fb, const AreliaGame *g, int x, int z){
 int32_t cx = x * 256 + 128, cz = z * 256 + 128;
 int mat = g->room == 4 || g->room == 2 || g->room == 8 ? M_RED : M_MARBLE, fog = fog_of(r3d_to_camera(&cam, cx, 200, cz).z);
 int sides = fog < 2 ? 8 : 6;
 aabb(fb, cx - 60, 0, cz - 60, cx + 60, 26, cz + 60, M_TRAV, M_TRAV, -1, 0, 0);
 frustum(fb, cx, cz, 50, 26, 46, 40, sides, M_TRAV, fog);
 frustum(fb, cx, cz, 44, 40, 36, 340, sides, mat, fog);
 if(fog < 2 && mat == M_RED) frustum(fb, cx, cz, 45, 40, 45, 130, sides, M_RED, fog);   /* the unfluted red lower drum */
 frustum(fb, cx, cz, 36, 340, 54, 362, sides, M_TRAV, fog);
 aabb(fb, cx - 62, 362, cz - 62, cx + 62, 392, cz + 62, M_TRAV, M_TRAV, -1, 0, 0);
}

static void low_cell(uint8_t *fb, const AreliaGame *g, int x, int z){
 int32_t x0 = x * 256, z0 = z * 256;
 switch(g->room){
  case 0: { /* the arena's stepped seats, rising away from the sand */
   int ox = x < 11 ? -1 : x > 12 ? 1 : 0, oz = z < 9 ? -1 : z > 11 ? 1 : 0;
   aabb(fb, x0, 0, z0, x0 + 256, 90, z0 + 256, M_TRAV, M_TRAV, M_RED, 40, 0);
   aabb(fb, x0 + (ox > 0 ? 128 : 0), 90, z0 + (oz > 0 ? 128 : 0), x0 + (ox < 0 ? 128 : 256), 180, z0 + (oz < 0 ? 128 : 256), M_TRAV, M_TRAV, -1, 0, 0);
   break;}
  case 1: { /* thermopolium counters with their sunken jars */
   int fog = fog_of(r3d_to_camera(&cam, x0 + 128, 100, z0 + 128).z);
   aabb(fb, x0 + 10, 0, z0 + 40, x0 + 246, 120, z0 + 216, M_MARBLE, M_MARBLE, M_RED, 50, 0);
   flat_disc(fb, x0 + 70, 121, z0 + 128, 40, C(M_BASALT, 0, fog));
   flat_disc(fb, x0 + 186, 121, z0 + 128, 40, C(M_BASALT, 0, fog));
   break;}
  case 2: case 8: aabb(fb, x0 + 16, 0, z0 + 60, x0 + 240, 70, z0 + 196, M_MARBLE, M_MARBLE, -1, 0, 0); break;  /* benches */
  case 5: /* the bronze dancing faun on its base in the impluvium */
   aabb(fb, x0 + 60, 0, z0 + 60, x0 + 196, 90, z0 + 196, M_MARBLE, M_MARBLE, M_TRAV, 20, 0);
   draw_model(fb, drusilia_parts, DRUSILIA_N - 1, x0 + 128, 90, z0 + 128, (int)(g->ticks * 2) & R3D_ANGLE_MASK, 0, 0, 5, 0, M_BRONZE);
   break;
  case WORLD_LAST: aabb(fb, x0 + 8, 0, z0 + 8, x0 + 248, 250, z0 + 248, M_TERRA, M_MARBLE, M_TRAV, 40, 0); break; /* warehouses */
  default:
   aabb(fb, x0, 0, z0, x0 + 256, 150, z0 + 256, M_MARBLE, M_MARBLE, M_TRAV, 30, 0);
   /* The Forum's bronze statue stands on the corner shared by its 2x2 base. */
   if(g->room == WORLD_FORUM_ROOM && x == 7 && world_cell(g->room, x + 1, z + 1) == T_LOW && world_cell(g->room, x, z - 1) != T_LOW)
    draw_model(fb, drusilia_parts, DRUSILIA_N - 1, (x + 1) * 256, 150, (z + 1) * 256, 384, 0, 0, 5, 0, M_BRONZE);
   break;
 }
}

static void prop_cell(uint8_t *fb, const AreliaGame *g, int x, int z){
 int32_t cx = x * 256 + 128, cz = z * 256 + 128;
 int fog = fog_of(r3d_to_camera(&cam, cx, 150, cz).z);
 switch(world_cell(g->room, x, z)){
  case T_TREE: /* an umbrella pine */
   frustum(fb, cx, cz, 22, 0, 16, 250, 6, M_HAIR, fog);
   frustum(fb, cx, cz, 40, 250, 125, 310, 8, M_GREEN, fog);
   frustum(fb, cx, cz, 125, 310, 60, 355, 8, M_GREEN, fog);
   break;
  case T_AMPHORA: {
   int k;
   for(k = 0; k < 4; k++){
    int32_t ax = cx + (k & 1 ? 52 : -52), az = cz + (k & 2 ? 52 : -52);
    frustum(fb, ax, az, 8, 0, 34, 70, 6, M_TERRA, fog);
    frustum(fb, ax, az, 34, 70, 12, 140, 6, M_TERRA, fog);
    frustum(fb, ax, az, 10, 140, 12, 170, 4, M_TERRA, fog);
   }
   break;}
  case T_FOUNTAIN:
   aabb(fb, cx - 110, 0, cz - 110, cx + 110, 70, cz + 110, M_BASALT, M_BASALT, -1, 0, 0);
   aabb(fb, cx - 90, 70, cz - 90, cx + 90, 72, cz + 90, M_WATER, M_WATER, -1, 0, 0);
   aabb(fb, cx - 30, 0, cz - 110, cx + 30, 180, cz - 70, M_TRAV, M_TRAV, -1, 0, 0);
   if(fog < 2) aabb(fb, cx - 8, 110, cz - 70, cx + 8, 124, cz - 30, M_BRONZE, M_BRONZE, -1, 0, 0);
   break;
  case T_MILL: /* the hourglass of a lava millstone */
   aabb(fb, cx - 90, 0, cz - 90, cx + 90, 30, cz + 90, M_TRAV, M_TRAV, -1, 0, 0);
   frustum(fb, cx, cz, 70, 30, 24, 120, 8, M_BASALT, fog);
   frustum(fb, cx, cz, 30, 120, 66, 180, 8, M_BASALT, fog);
   frustum(fb, cx, cz, 66, 180, 30, 250, 8, M_BASALT, fog);
   aabb(fb, cx - 120, 150, cz - 10, cx + 120, 166, cz + 10, M_HAIR, M_HAIR, -1, 0, 0);
   break;
  default: break;
 }
}

static void arch_cell(uint8_t *fb, int x, int z){
 aabb(fb, x * 256, 330, z * 256, x * 256 + 256, WALL_H + 50, z * 256 + 256, M_TERRA, M_TRAV, -1, 0, 0);
}

static void draw_entity(uint8_t *fb, const AreliaGame *g, int i){
 const AreliaEntity *e = &g->ent[i];
 static const uint8_t cloth[WORLD_ROOMS] = {M_MARBLE, M_OCHRE, M_RED, M_GREEN, M_RED, M_OCHRE, M_MARBLE, M_RED, M_GREEN, M_OCHRE};
 int pose = 0;
 switch(e->type){
  case E_LOOTER:
   blob_shadow(fb, e->x, e->z, 80);
   pose = e->state == AI_WINDUP ? 3 : e->state == AI_SWING ? 4 : e->state == AI_FALL ? 7 : 0;
   draw_model(fb, looter_parts, NPARTS(looter_parts), e->x, 0, e->z, e->yaw, M_LOOTER, e->state == AI_CHASE ? (int)g->ticks * 12 : 0, pose,
              e->flash & 2 || (e->state == AI_WINDUP && (e->timer & 4)), 0);
   break;
  case E_CITIZEN:
   blob_shadow(fb, e->x, e->z, 70);
   draw_model(fb, drusilia_parts, DRUSILIA_N - 1, e->x, 0, e->z, e->yaw, cloth[g->room % WORLD_ROOMS], 0,
              e->state == AI_LEAVE || (g->ticks / 20 + (unsigned)i) % 4 == 0 ? 5 : 0, 0, 0);
   break;
  case E_RUBBLE: draw_model(fb, rubble_parts, NPARTS(rubble_parts), e->x, 0, e->z, 0, 0, 0, 0, e->flash & 2, 0); break;
  case E_ALTAR: draw_model(fb, altar_parts, (g->ticks & 4) ? 5 : 4, e->x, 0, e->z, 0, 0, 0, 0, 0, 0); break;
  case E_SEAL: draw_model(fb, seal_parts, (g->ticks & 8) || e->state ? NPARTS(seal_parts) : 3, e->x, e->state ? -(60 - e->timer) * 5 : 0, e->z, e->yaw, 0, 0, 0, 0, 0); break;
  case E_DOOR: draw_model(fb, door_parts, NPARTS(door_parts), e->x, e->state ? (30 - e->timer) * 9 : 0, e->z, e->yaw, 0, 0, 0, 0, 0); break;
  case E_BOAT: draw_model(fb, boat_parts, NPARTS(boat_parts), e->x - (g->mode == MODE_WON ? g->story * 3 : 0), (r3d_sin((int)g->ticks * 8) * 10 >> 14) - 20,
                          e->z, e->yaw, 0, 0, 0, 0, 0); break;
  case E_KEY:
   blob_shadow(fb, e->x, e->z, 30);
   draw_model(fb, key_parts, 3, e->x, 70 + (r3d_sin((int)g->ticks * 12) * 16 >> 14), e->z, (int)(g->ticks * 14), 0, 0, 0, 0, 0); break;
  case E_LIFE: blob_shadow(fb, e->x, e->z, 30); draw_model(fb, life_parts, 3, e->x, 4, e->z, (int)(g->ticks * 10), 0, 0, 0, 0, 0); break;
  default: break;
 }
}

static void draw_player(uint8_t *fb, const AreliaGame *g){
 int pose = g->action == ACT_STRIKE ? (g->action_t > 4 ? 1 : 0) : g->action == ACT_ROLL ? 2 : g->action == ACT_TIBIA ? 6 : 0;
 if(g->mode == MODE_DEAD) pose = 7;
 if(g->invuln && g->action != ACT_ROLL && (g->invuln & 2) && g->mode == MODE_PLAY) return;
 blob_shadow(fb, g->px, g->pz, 70);
 draw_model(fb, drusilia_parts, DRUSILIA_N, g->px, 0, g->pz, g->pyaw, M_TEAL, g->walk, pose, 0, 0);
}

static void insert_item(int *n, int32_t x, int32_t z, int kind, int a, int b){
 R3Vec v; int32_t lim;
 if(*n >= MAX_ITEMS) return;
 v = r3d_to_camera(&cam, x, 150, z);
 if(v.z < -300 || v.z > 3400) return;
 lim = v.z * (R3D_W / 2) / R3D_FOCAL + 420;
 if(v.x > lim || v.x < -lim) return;
 items[*n].key = (x - cam.x) / 4 * ((x - cam.x) / 4) + (z - cam.z) / 4 * ((z - cam.z) / 4);
 items[*n].kind = (uint8_t)kind; items[*n].a = (uint8_t)a; items[*n].b = (uint8_t)b;
 (*n)++;
}

static void scene(uint8_t *fb, const AreliaGame *g){
 int n = 0, x, z, i, j;
 for(z = 0; z < WORLD_H; z++) for(x = 0; x < WORLD_W; x++){
  char t = world_maps[g->room][z][x];
  switch(t){
   case T_WALL:
    /* A camera pulled against a wall may sit over it: skip that cell. */
    if((cam.x >> 8) == x && (cam.z >> 8) == z) break;
    insert_item(&n, x * 256 + 128, z * 256 + 128, I_WALL, x, z); break;
   case T_COLUMN: insert_item(&n, x * 256 + 128, z * 256 + 128, I_COLUMN, x, z); break;
   case T_LOW: insert_item(&n, x * 256 + 128, z * 256 + 128, I_LOW, x, z); break;
   case T_DOOR: insert_item(&n, x * 256 + 128, z * 256 + 128, I_ARCH, x, z); break;
   case T_TREE: case T_AMPHORA: case T_FOUNTAIN: case T_MILL: insert_item(&n, x * 256 + 128, z * 256 + 128, I_PROP, x, z); break;
   default: break;
  }
 }
 for(i = 0; i < g->ent_count; i++) if(g->ent[i].alive || g->ent[i].type == E_BOAT)
  insert_item(&n, g->ent[i].x - (g->ent[i].type == E_BOAT && g->mode == MODE_WON ? g->story * 3 : 0), g->ent[i].z, I_ENT, i, 0);
 if(g->mode != MODE_TITLE && g->mode != MODE_WON) insert_item(&n, g->px, g->pz, I_PLAYER, 0, 0);
 for(i = 0; i < g->lapilli_n; i++) insert_item(&n, g->lap_x[i], g->lap_z[i], I_LAP, i, 0);
 /* Far to near (insertion sort; n is small). */
 for(i = 1; i < n; i++){Item it = items[i]; j = i - 1; while(j >= 0 && items[j].key < it.key){items[j + 1] = items[j]; j--;} items[j + 1] = it;}
 for(i = 0; i < n; i++){
  const Item *it = &items[i];
  switch(it->kind){
   case I_WALL: wall_cell(fb, g, it->a, it->b); break;
   case I_COLUMN: column_cell(fb, g, it->a, it->b); break;
   case I_LOW: low_cell(fb, g, it->a, it->b); break;
   case I_PROP: prop_cell(fb, g, it->a, it->b); break;
   case I_ARCH: arch_cell(fb, it->a, it->b); break;
   case I_ENT: draw_entity(fb, g, it->a); break;
   case I_PLAYER: draw_player(fb, g); break;
   case I_LAP: {
    int k = it->a, t = g->lap_t[k];
    blob_shadow(fb, g->lap_x[k], g->lap_z[k], 120 - t * 2);
    if(t < 30){
     aabb(fb, g->lap_x[k] - 30, t * 24, g->lap_z[k] - 30, g->lap_x[k] + 30, t * 24 + 60, g->lap_z[k] + 30, M_TERRA, M_ASH, -1, 0, 0);
     aabb(fb, g->lap_x[k] - 12, t * 24 + 60, g->lap_z[k] - 12, g->lap_x[k] + 12, t * 24 + 140, g->lap_z[k] + 12, M_ASH, M_ASH, -1, 0, 0);
    }
    break;}
   default: break;
  }
 }
}

/* ------------------------------------------------------------ interface */
/* Everything below draws in native 320x200 pixels. */
static void shadow_text(uint8_t *fb, int x, int y, const char *s, uint8_t c, int scale){
 r3d_text(fb, x + 1, y + 1, s, UI_BLACK, scale); r3d_text(fb, x, y, s, c, scale);
}
/* Outlined text with a top-to-bottom colour ramp. */
static void outline_text(uint8_t *fb, int x, int y, const char *s, const uint8_t *ramp, int n, int scale){
 int d = scale > 2 ? 2 : 1;
 r3d_text(fb, x - d, y, s, UI_BLACK, scale); r3d_text(fb, x + d, y, s, UI_BLACK, scale);
 r3d_text(fb, x, y - d, s, UI_BLACK, scale); r3d_text(fb, x, y + d + 1, s, UI_BLACK, scale);
 r3d_text_ramp(fb, x, y, s, ramp, n, scale);
}
static void center_text(uint8_t *fb, int y, const char *s, uint8_t c, int scale){shadow_text(fb, (R3D_W - r3d_text_width(s, scale)) / 2, y, s, c, scale);}
static const uint8_t gold_ramp[6] = {UI_WHITE, UI_GOLD, UI_GOLD, FIX(M_BRONZE, 3), FIX(M_BRONZE, 3), FIX(M_BRONZE, 2)};

/* Darken the scene behind a panel (keeps hue and fog, drops the light). */
static void dim_rect(uint8_t *fb, int x, int y, int w, int h){
 int i, j, x1 = x + w, y1 = y + h;
 if(x < 0) x = 0;
 if(y < 0) y = 0;
 if(x1 > R3D_W) x1 = R3D_W;
 if(y1 > R3D_H) y1 = R3D_H;
 for(j = y; j < y1; j++){
  uint8_t *p = fb + j * R3D_W;
  for(i = x; i < x1; i++){uint8_t c = p[i]; p[i] = c < 16 ? (uint8_t)(c >> 2) : c < 240 ? (uint8_t)(c & 0xf3) : UI_SHADOW;}
 }
}
static void frame_rect(uint8_t *fb, int x, int y, int w, int h, uint8_t c){
 r3d_rect(fb, x, y, w, 1, c); r3d_rect(fb, x, y + h - 1, w, 1, c); r3d_rect(fb, x, y, 1, h, c); r3d_rect(fb, x + w - 1, y, 1, h, c);
}
/* A dimmed glass panel with a gold rule and a dark inner line. */
static void panel(uint8_t *fb, int x, int y, int w, int h){
 dim_rect(fb, x, y, w, h);
 frame_rect(fb, x, y, w, h, UI_BORDER);
 frame_rect(fb, x + 1, y + 1, w - 2, h - 2, UI_BLACK);
 r3d_rect(fb, x + 2, y, w - 4, 1, UI_GOLD);
}
/* The running Greek key along a band 8 pixels tall. */
static void meander(uint8_t *fb, int y, uint8_t c){
 static const uint8_t tile[8] = {0xfe, 0x82, 0xba, 0xaa, 0xa2, 0xbe, 0x80, 0xff};
 int x, j;
 for(j = 0; j < 8; j++) for(x = 0; x < R3D_W; x++) if(tile[j] & (0x80 >> (x & 7))) r3d_pixel(fb, x, y + j, c);
}
/* A round controller button with its letter. */
static void button(uint8_t *fb, int x, int y, const char *label, uint8_t c){
 r3d_disc(fb, x, y, 5, UI_BLACK); r3d_disc(fb, x, y, 4, c);
 r3d_text(fb, x - r3d_text_width(label, 1) / 2, y - 3, label, UI_BLACK, 1);
}

/* An amphora of life: two halves of wine. */
static void amphora(uint8_t *fb, int x, int y, int fill){
 static const uint8_t half[15] = {2, 1, 1, 1, 2, 4, 5, 5, 5, 5, 4, 4, 3, 2, 1};
 int j, cx = x + 6;
 r3d_rect(fb, cx - 3, y + 2, 1, 4, UI_BLACK); r3d_rect(fb, cx + 3, y + 2, 1, 4, UI_BLACK);     /* handles */
 r3d_rect(fb, cx - 4, y + 2, 1, 3, UI_BORDER); r3d_rect(fb, cx + 4, y + 2, 1, 3, UI_BORDER);
 for(j = 0; j < 15; j++){
  int w = half[j]; uint8_t c = j < 4 ? UI_BORDER : (fill >= 2 || (fill == 1 && j >= 9)) ? UI_AMPHORA : UI_EMPTY;
  r3d_rect(fb, cx - w - 1, y + j, 2 * w + 3, 1, UI_BLACK);
  r3d_rect(fb, cx - w, y + j, 2 * w + 1, 1, c);
  if(j > 5 && j < 12 && c == UI_AMPHORA) r3d_pixel(fb, cx - w + 1, y + j, UI_ORANGE);
 }
 r3d_rect(fb, cx - 2, y + 15, 5, 1, UI_BLACK);
}

static void key_icon(uint8_t *fb, int x, int y){
 r3d_disc(fb, x + 3, y + 3, 3, UI_BLACK); r3d_disc(fb, x + 3, y + 3, 2, UI_GOLD); r3d_pixel(fb, x + 3, y + 3, UI_BLACK);
 r3d_rect(fb, x + 5, y + 2, 8, 3, UI_BLACK); r3d_rect(fb, x + 6, y + 3, 7, 1, UI_GOLD);
 r3d_rect(fb, x + 10, y + 4, 1, 3, UI_GOLD); r3d_rect(fb, x + 12, y + 4, 1, 2, UI_GOLD);
}

static void citizen_icon(uint8_t *fb, int x, int y, int saved){
 uint8_t c = saved ? UI_GOLD : UI_GREY;
 r3d_disc(fb, x + 2, y + 2, 2, UI_BLACK); r3d_rect(fb, x, y + 4, 5, 7, UI_BLACK);
 r3d_disc(fb, x + 2, y + 2, 1, c); r3d_rect(fb, x + 1, y + 5, 3, 5, c);
 if(saved) r3d_pixel(fb, x + 1, y + 5, UI_WHITE);
}

static void hud(uint8_t *fb, const AreliaGame *g){
 int i; char num[4];
 for(i = 0; i < 3; i++){int f = g->hp - i * 2; amphora(fb, 6 + i * 15, 5, f < 0 ? 0 : f > 2 ? 2 : f);}
 key_icon(fb, 8, 25);
 num[0] = 'x'; num[1] = (char)('0' + (g->keys > 9 ? 9 : g->keys)); num[2] = 0;
 shadow_text(fb, 24, 24, num, UI_TEXT, 1);
 /* The rescued citizens, one per district, and the Sibyl's call. */
 for(i = 0; i < ARELIA_ROOMS; i++) citizen_icon(fb, R3D_W - 8 - (ARELIA_ROOMS - i) * 8, 5, g->rescued & (1u << i));
 if(g->song_known){
  int x0 = R3D_W - 18 - ARELIA_ROOMS * 8 - 14;
  r3d_line(fb, x0, 16, x0 + 10, 5, UI_BLACK); r3d_line(fb, x0 + 1, 16, x0 + 11, 5, UI_GOLD);
  r3d_pixel(fb, x0 + 4, 12, UI_BLACK); r3d_pixel(fb, x0 + 7, 9, UI_BLACK);
 }
 if(g->prompt && !g->dialogue && g->action != ACT_TIBIA){
  static const char labels[4][8] = {"", "Rescue", "Check", "Talk"};
  int w = r3d_text_width(labels[g->prompt & 3], 1) + 22;
  panel(fb, R3D_W - w - 6, 20, w, 15);
  button(fb, R3D_W - w + 3, 27, "B", UI_GREEN);
  shadow_text(fb, R3D_W - w + 12, 24, labels[g->prompt & 3], UI_TEXT, 1);
 }
}

/* Dialogue: a glass box at the bottom, '|' separates up to three lines, the
 * speaker's name sits on a tab; the text appears two characters per frame,
 * as the logic expects. */
static void dialogue_box(uint8_t *fb, const AreliaGame *g){
 const char *s = game_dialogue_text(g->dialogue);
 char line[3][64], name[16]; int ln = 0, n = 0, shown = g->dialogue_t * 2, k = 0, i, start = 0;
 name[0] = 0;
 for(i = 0; s[i] && s[i] != '|' && i < 15; i++) if(s[i] == ':'){
  int j; for(j = 0; j < i; j++) name[j] = s[j];
  name[i] = 0; start = i + 2; break;
 }
 line[0][0] = line[1][0] = line[2][0] = 0;
 for(i = start; s[i] && ln < 3; i++){
  if(s[i] == '|'){line[ln][n] = 0; ln++; n = 0; continue;}
  if(k < shown && n < 63){line[ln][n++] = s[i]; line[ln][n] = 0;}
  k++;
 }
 panel(fb, 8, 148, R3D_W - 16, 46);
 if(name[0]){
  int w = r3d_text_width(name, 1) + 12;
  panel(fb, 14, 138, w, 13);
  shadow_text(fb, 20, 140, name, UI_GOLD, 1);
 }
 for(i = 0; i < 3; i++) shadow_text(fb, 16, 155 + i * 12, line[i], UI_TEXT, 1);
 if(k <= shown && (g->ticks & 8)){
  r3d_rect(fb, R3D_W - 22, 185, 7, 1, UI_GOLD); r3d_rect(fb, R3D_W - 21, 186, 5, 1, UI_GOLD); r3d_rect(fb, R3D_W - 20, 187, 3, 1, UI_GOLD);
 }
}

/* The tibia staff: the notes played so far over five lines. */
static void tibia_staff(uint8_t *fb, const AreliaGame *g){
 static const char names[5][2] = {"^", "<", ">", "v", "A"};
 static const uint8_t colors[5] = {UI_GOLD, UI_CYAN, UI_GREEN, UI_ORANGE, UI_RED};
 int i, n = g->note_count > 6 ? 6 : g->note_count;
 panel(fb, 40, 140, R3D_W - 80, 52);
 shadow_text(fb, 48, 144, "Tibia", UI_GOLD, 1);
 button(fb, R3D_W - 92, 148, "B", UI_GREEN); shadow_text(fb, R3D_W - 84, 144, "lowers", UI_TEXT, 1);
 for(i = 0; i < 5; i++) r3d_rect(fb, 48, 158 + i * 6, R3D_W - 96, 1, UI_BORDER);
 for(i = 0; i < n; i++){
  int note = g->notes[8 - n + i], x = 70 + i * 34, y = 182 - (note < 4 ? 3 - note : 4) * 6;
  r3d_rect(fb, x + 6, y - 16, 1, 16, UI_BLACK);
  r3d_disc(fb, x, y, 6, UI_BLACK); r3d_disc(fb, x, y, 5, colors[note]);
  r3d_text(fb, x - r3d_text_width(names[note], 1) / 2, y - 4, names[note], UI_BLACK, 1);
 }
}

static void focus_marks(uint8_t *fb, const AreliaGame *g){
 const AreliaEntity *e = &g->ent[g->focus - 1];
 R3Vec v = r3d_to_camera(&cam, e->x, 300 + (r3d_sin((int)g->ticks * 16) * 20 >> 14), e->z); int sx, sy, j;
 r3d_rect(fb, 0, 0, R3D_W, 14, UI_BLACK); r3d_rect(fb, 0, R3D_H - 14, R3D_W, 14, UI_BLACK);
 if(v.z > R3D_NEAR && r3d_project(&v, &sx, &sy) && sx > 8 && sx < R3D_W - 8 && sy > 8 && sy < R3D_H - 8)
  for(j = 0; j < 7; j++){
   r3d_rect(fb, sx - 7 + j, sy - 7 + j, 15 - 2 * j, 1, j == 0 || j == 6 ? UI_BLACK : j < 3 ? UI_GOLD : FIX(M_BRONZE, 3));
   r3d_pixel(fb, sx - 8 + j, sy - 7 + j, UI_BLACK); r3d_pixel(fb, sx + 8 - j, sy - 7 + j, UI_BLACK);
  }
}

static void ash_fall(uint8_t *fb, const AreliaGame *g, int e){
 int i, n = e / 2;
 for(i = 0; i < n; i++){
  uint32_t h = (uint32_t)i * 2654435761u;
  int x = (int)((h >> 8) % R3D_W + (g->ticks / 2 + (unsigned)i) % 13) % R3D_W;
  int y = (int)((h >> 16) % R3D_H + g->ticks * (2 + (unsigned)i % 3)) % R3D_H;
  r3d_rect(fb, x, y, 1 + (i & 1), 1 + ((i >> 1) & 1), i & 1 ? UI_GREY : UI_EMPTY);
 }
 if(e >= 140) for(i = 0; i < 10; i++){                         /* embers rising */
  uint32_t h = (uint32_t)(i + 77) * 2246822519u;
  int x = (int)((h >> 8) % R3D_W + (unsigned)(r3d_sin((int)g->ticks * 4 + i * 100) * 6 >> 14)) % R3D_W;
  int y = R3D_H - 1 - (int)(((h >> 16) % R3D_H + g->ticks * 2) % R3D_H);
  r3d_pixel(fb, x, y, i & 1 ? UI_ORANGE : UI_LAVA);
 }
}

/* The plan of Pompeii and its coastal plain: the lava spur the city stands
 * on, with its cliffs to the south and west, the walls, gates and main
 * streets, the Sarno and the shore of AD 79 to the west-south-west,
 * Vesuvius beyond the northern edge, and Drusilia's route. Plan units are
 * 10 m (world.h), scaled by num/16. */
#define PX(v) (ox + (int)(v) * num / 16)
#define PY(v) (oy + (int)(v) * num / 16)
static void plan_fill(uint8_t *fb, const uint8_t (*pts)[2], int n, int ox, int oy, int num, uint8_t c){
 int32_t sx[WORLD_PLAN_POINTS + 2], sy[WORLD_PLAN_POINTS + 2]; int i;
 for(i = 0; i < n && i < WORLD_PLAN_POINTS + 2; i++){sx[i] = PX(pts[i][0]) * 16 + 8; sy[i] = PY(pts[i][1]) * 16 + 8;}
 r3d_fill(fb, sx, sy, i, c);
}
static void plan_line(uint8_t *fb, const uint8_t (*pts)[2], int n, int ox, int oy, int num, int closed, int wide, uint8_t c){
 int i;
 for(i = 0; i + 1 < n + closed; i++){
  int j = (i + 1) % n, x0 = PX(pts[i][0]), y0 = PY(pts[i][1]), x1 = PX(pts[j][0]), y1 = PY(pts[j][1]);
  r3d_line(fb, x0, y0, x1, y1, c);
  if(wide){r3d_line(fb, x0, y0 + 1, x1, y1 + 1, c); r3d_line(fb, x0 + 1, y0, x1 + 1, y1, c);}
 }
}
static void plan_label(uint8_t *fb, int x, int y, const char *s, uint8_t c){
 int w = r3d_text_width(s, 1);
 if(x + w > R3D_W - 12) x = R3D_W - 12 - w;
 if(x < 12) x = 12;
 shadow_text(fb, x, y, s, c, 1);
}
/* A district's name for the key: "THE " dropped, then in title case with
 * "of", "the" and "dell'" in lower case ("House of the Faun"). */
static void key_name(char *out, const char *s){
 int n = 0, start = 1, k;
 if(s[0] == 'T' && s[1] == 'H' && s[2] == 'E' && s[3] == ' ') s += 4;
 for(k = 0; s[k] && n < 23; k++){
  char c = s[k];
  int word_lower = start && ((s[k] == 'O' && s[k + 1] == 'F' && s[k + 2] == ' ') || (s[k] == 'T' && s[k + 1] == 'H' && s[k + 2] == 'E' && s[k + 3] == ' ')
                             || (s[k] == 'D' && s[k + 1] == 'E' && s[k + 2] == 'L' && s[k + 3] == 'L')) && k > 0;
  if(c >= 'A' && c <= 'Z' && (!start || word_lower)) c = (char)(c + 32);
  out[n++] = c;
  start = c == ' ' || c == '\'' ;
  if(word_lower) start = 0;
 }
 out[n] = 0;
}

static void city_plan(uint8_t *fb, const AreliaGame *g, int ox, int oy, int num, int labels){
 /* Where each district's number sits around its marker (left edge, top). */
 static const int8_t place[WORLD_ROOMS][2] = {{-2, 4}, {-2, 4}, {-2, 4}, {5, -4}, {5, -9}, {5, -2},
                                              {5, -9}, {-3, 4}, {-12, -9}, {5, -4}};
 int i, j, w = WORLD_PLAN_W * num / 16, h = WORLD_PLAN_H * num / 16;
 char nb[3];
 /* The cultivated plain of the Sarno, then the sea west of the shore. */
 r3d_rect(fb, ox, oy, w, h, FIX(M_GREEN, 2));
 for(j = 0; j < h; j += 3) for(i = (j * 5) & 7; i < w; i += 9) r3d_pixel(fb, ox + i, oy + j, FIX(M_GREEN, 1));
 {int32_t sx[WORLD_COAST_POINTS + 1], sy[WORLD_COAST_POINTS + 1];
  for(i = 0; i < WORLD_COAST_POINTS; i++){sx[i] = PX(world_plan_coast[i][0]) * 16 + 8; sy[i] = PY(world_plan_coast[i][1]) * 16 + 8;}
  sx[i] = PX(0) * 16 + 8; sy[i] = PY(WORLD_PLAN_H) * 16 + 8;
  r3d_fill(fb, sx, sy, WORLD_COAST_POINTS + 1, FIX(M_WATER, 2));}
 for(j = 2; j < h; j += 5){         /* waves, parallel to the shore */
  int k, xe = 0, y = oy + j;
  for(k = 0; k + 1 < WORLD_COAST_POINTS; k++){
   int ya = PY(world_plan_coast[k][1]), yb = PY(world_plan_coast[k + 1][1]);
   if(y >= ya && y <= yb && yb > ya){xe = PX(world_plan_coast[k][0]) + (PX(world_plan_coast[k + 1][0]) - PX(world_plan_coast[k][0])) * (y - ya) / (yb - ya); break;}
  }
  if(y > PY(world_plan_coast[WORLD_COAST_POINTS - 1][1])) xe = PX(world_plan_coast[WORLD_COAST_POINTS - 1][0]);
  for(i = ox + ((j * 3) & 7); i + 3 < xe - 3; i += 9) r3d_rect(fb, i, y, 3, 1, FIX(M_WATER, 3));
 }
 plan_line(fb, world_plan_coast, WORLD_COAST_POINTS, ox, oy, num, 0, num >= 10, FIX(M_TRAV, 3));   /* the beach */
 plan_line(fb, world_plan_sarno, WORLD_SARNO_POINTS, ox, oy, num, 0, num >= 10, FIX(M_WATER, 1));
 /* The lava spur, about 40 m above the sea; cliffs where it falls to the south and west. */
 plan_fill(fb, world_plan_plateau, WORLD_PLAN_POINTS, ox, oy, num, FIX(M_OCHRE, 3));
 if(num >= 10) for(i = 0; i < WORLD_PLAN_POINTS; i++){
  int k, x0, y0, x1, y1, nx, ny, len, steps;
  j = (i + 1) % WORLD_PLAN_POINTS;
  x0 = PX(world_plan_plateau[i][0]); y0 = PY(world_plan_plateau[i][1]); x1 = PX(world_plan_plateau[j][0]); y1 = PY(world_plan_plateau[j][1]);
  nx = y1 - y0; ny = x0 - x1;                         /* outward normal (clockwise on screen) */
  if(!(ny > 0 || nx < -(ny < 0 ? -ny : ny))) continue;   /* the north and east slopes are gentle */
  len = r3d_dist(nx, ny); if(!len) continue;
  steps = len / 3;
  for(k = 1; k < steps; k++){
   int px = x0 + (x1 - x0) * k / steps, py = y0 + (y1 - y0) * k / steps;
   r3d_line(fb, px, py, px + nx * 4 / len, py + ny * 4 / len, FIX(M_HAIR, 1));
  }
 }
 /* The city inside its walls, the streets and the roads out of the gates. */
 plan_fill(fb, world_plan_walls, WORLD_PLAN_POINTS, ox, oy, num, FIX(M_TRAV, 3));
 for(i = 0; i < WORLD_STREETS; i++)
  r3d_line(fb, PX(world_plan_streets[i][0]), PY(world_plan_streets[i][1]), PX(world_plan_streets[i][2]), PY(world_plan_streets[i][3]), FIX(M_TRAV, 1));
 plan_line(fb, world_plan_walls, WORLD_PLAN_POINTS, ox, oy, num, 1, 0, FIX(M_BASALT, 0));
 if(num >= 10){
  for(i = 0; i < WORLD_GATES; i++) r3d_rect(fb, PX(world_plan_gates[i][0]) - 1, PY(world_plan_gates[i][1]) - 1, 3, 3, FIX(M_RED, 1));
  r3d_rect(fb, PX(world_plan_villa[0]) - 2, PY(world_plan_villa[1]) - 2, 5, 4, FIX(M_RED, 2));
 }
 /* Vesuvius, 8 km north-north-west, beyond the edge of the plan. */
 {int vx = PX(world_plan_vesuvius[0]), vy = PY(world_plan_vesuvius[1]) + 1, k, hgt = num >= 10 ? 8 : 3;
  for(k = 0; k < hgt; k++) r3d_rect(fb, vx - k * 2, vy + k, 4 * k + 1, 1, k < 2 ? FIX(M_ASH, 0) : FIX(M_ASH, 1));
  if(g->palette_phase >= 2 && num >= 10) r3d_disc(fb, vx, vy + 1, 1 + (g->palette_phase > 6 ? 2 : 1), FIX(M_ASH, 2));
  if(labels) shadow_text(fb, vx + 18, vy, "Vesuvius 8 km", UI_TEXT, 1);}
 /* The route, walked so far in gold. */
 for(i = 0; i + 1 < ARELIA_ROOMS; i++){
  int x0 = PX(world_plan_xy[i][0]), y0 = PY(world_plan_xy[i][1]), x1 = PX(world_plan_xy[i + 1][0]), y1 = PY(world_plan_xy[i + 1][1]);
  uint8_t c = i < g->room ? UI_GOLD : UI_BORDER;
  r3d_line(fb, x0, y0, x1, y1, c);
  if(num >= 10) r3d_line(fb, x0, y0 + 1, x1, y1 + 1, c);
 }
 for(i = 0; i < ARELIA_ROOMS; i++){
  int x = PX(world_plan_xy[i][0]), y = PY(world_plan_xy[i][1]), here = i == g->room;
  r3d_disc(fb, x, y, here ? 3 : 2, UI_BLACK);
  r3d_disc(fb, x, y, here ? 2 : 1, here ? ((g->ticks & 16) ? UI_WHITE : UI_RED) : (g->rescued & (1u << i)) ? UI_GOLD : UI_EMPTY);
  if(labels){
   nb[0] = (char)(i + 1 >= 10 ? '1' : '1' + i); nb[1] = (char)(i + 1 >= 10 ? '0' : 0); nb[2] = 0;
   shadow_text(fb, x + place[i][0], y + place[i][1], nb, here ? UI_WHITE : UI_TEXT, 1);
  }
 }
 /* The key to the numbered districts, over the plain north of the shore. */
 if(labels){
  int lx = PX(2), ly = PY(26), lw = 0; char nm[24];
  for(i = 0; i < ARELIA_ROOMS; i++){key_name(nm, world_room_names[i]); if(r3d_text_width(nm, 1) > lw) lw = r3d_text_width(nm, 1);}
  dim_rect(fb, lx - 2, ly - 2, lw + 26, ARELIA_ROOMS * 9 + 3);
  for(i = 0; i < ARELIA_ROOMS; i++){
   int here = i == g->room, y = ly + i * 9;
   key_name(nm, world_room_names[i]);
   nb[0] = (char)(i + 1 >= 10 ? '1' : '1' + i); nb[1] = (char)(i + 1 >= 10 ? '0' : 0); nb[2] = 0;
   r3d_text(fb, lx + 12 - r3d_text_width(nb, 1), y, nb, here ? UI_WHITE : UI_TEXT, 1);
   r3d_disc(fb, lx + 16, y + 4, 1, (g->rescued & (1u << i)) ? UI_GOLD : UI_EMPTY);
   r3d_text(fb, lx + 20, y, nm, here ? UI_WHITE : (g->rescued & (1u << i)) ? UI_GOLD : UI_TEXT, 1);
  }
 }
 if(labels){
  plan_label(fb, PX(world_plan_villa[0]) - 50, PY(world_plan_villa[1]) - 12, "Villa of the Mysteries", UI_TEXT);
  shadow_text(fb, PX(88), PY(119), "Sarno", FIX(M_WATER, 3), 1);
  shadow_text(fb, PX(2), PY(118), "Sea", FIX(M_WATER, 3), 1);
  /* North, and a 500 m scale. */
  {int nx = PX(219), ny = PY(4); r3d_line(fb, nx, ny + 10, nx, ny, UI_BLACK); r3d_line(fb, nx - 3, ny + 3, nx, ny, UI_BLACK); r3d_line(fb, nx + 3, ny + 3, nx, ny, UI_BLACK);
   r3d_text(fb, nx - 2, ny + 12, "N", UI_BLACK, 1);}
  {int sx = PX(150), sy = PY(124), sw = 50 * num / 16;
   r3d_rect(fb, sx, sy, sw, 2, UI_BLACK); r3d_rect(fb, sx, sy - 2, 1, 6, UI_BLACK); r3d_rect(fb, sx + sw - 1, sy - 2, 1, 6, UI_BLACK);
   r3d_rect(fb, sx + sw / 2, sy, sw / 2, 2, UI_TEXT);
   r3d_text(fb, sx + sw + 4, sy - 4, "500 m", UI_BLACK, 1);}
 }
}
#undef PX
#undef PY

static void map_view(uint8_t *fb, const AreliaGame *g){
 r3d_rect(fb, 6, 6, R3D_W - 12, R3D_H - 12, FIX(M_TRAV, 2));
 frame_rect(fb, 6, 6, R3D_W - 12, R3D_H - 12, UI_BLACK); frame_rect(fb, 8, 8, R3D_W - 16, R3D_H - 16, FIX(M_BRONZE, 1));
 r3d_rect(fb, 9, 9, R3D_W - 18, 12, FIX(M_RED, 1));
 {const uint8_t ramp[2] = {UI_WHITE, UI_GOLD}; outline_text(fb, 14, 10, "POMPEII  AD 79", ramp, 2, 1);}
 shadow_text(fb, R3D_W - 14 - r3d_text_width(world_room_regio[g->room], 1), 10, world_room_regio[g->room], UI_TEXT, 1);
 city_plan(fb, g, 12, 22, 21, 1);
 frame_rect(fb, 12, 22, WORLD_PLAN_W * 21 / 16, WORLD_PLAN_H * 21 / 16, FIX(M_BRONZE, 1));
}

static void overlay_title(uint8_t *fb, const AreliaGame *g){
 dim_rect(fb, 0, 0, R3D_W, 92);
 r3d_rect(fb, 0, 0, R3D_W, 12, UI_BLACK); r3d_rect(fb, 0, R3D_H - 14, R3D_W, 14, UI_BLACK);
 meander(fb, 2, UI_BORDER); meander(fb, R3D_H - 11, UI_BORDER);
 outline_text(fb, (R3D_W - r3d_text_width("POMPEII", 4)) / 2, 22, "POMPEII", gold_ramp, 6, 4);
 {const uint8_t ramp[2] = {UI_WHITE, UI_TEXT}; outline_text(fb, (R3D_W - r3d_text_width("The Last Song of Vesuvius", 2)) / 2, 66, "The Last Song of Vesuvius", ramp, 2, 2);}
 if(g->ticks & 16) center_text(fb, 128, "Press START", UI_WHITE, 1);
 center_text(fb, 172, "AD 79 - an original adventure", UI_GREY, 1);
}

static void overlay_dead(uint8_t *fb, const AreliaGame *g){
 static const uint8_t red[3] = {UI_LAVA, UI_RED, UI_RED};
 if(g->story > 10) dim_rect(fb, 0, 0, R3D_W, R3D_H);
 outline_text(fb, (R3D_W - r3d_text_width("The ash closes in", 2)) / 2, 70, "The ash closes in", red, 3, 2);
 if(g->story > 30) center_text(fb, 110, "START: rise again", UI_TEXT, 1);
}

static void overlay_won(uint8_t *fb, const AreliaGame *g){
 int bars = g->story < 40 ? g->story / 2 : 20;
 r3d_rect(fb, 0, 0, R3D_W, bars, UI_BLACK); r3d_rect(fb, 0, R3D_H - bars, R3D_W, bars, UI_BLACK);
 if(g->story > 60) outline_text(fb, (R3D_W - r3d_text_width("The boats pull away", 2)) / 2, 26, "The boats pull away", gold_ramp, 6, 2);
 if(g->story > 140) center_text(fb, 50, "Ten lives carried out to sea", UI_TEXT, 1);
 if(g->story > 240) center_text(fb, 146, "The city sleeps under the ash,", UI_TEXT, 1);
 if(g->story > 300) center_text(fb, 158, "but its song is remembered.", UI_GOLD, 1);
 if(g->story >= 360 && (g->ticks & 16)) center_text(fb, R3D_H - 14, "START", UI_WHITE, 1);
}

void game_render(const AreliaGame *g, uint8_t *fb){
 int e = eruption(g);
 cam.x = g->cam_x; cam.y = g->cam_y; cam.z = g->cam_z;
 cam.yaw = g->cam_yaw; cam.pitch = g->cam_pitch;
 r3d_camera_setup(&cam);
 sky(fb, g);
 ground(fb, g);
 scene(fb, g);
 if(e >= 80) ash_fall(fb, g, e);
 switch(g->mode){
  case MODE_TITLE: overlay_title(fb, g); return;
  case MODE_DEAD: overlay_dead(fb, g); return;
  case MODE_WON: overlay_won(fb, g); return;
  default: break;
 }
 if(g->map_open){map_view(fb, g); return;}
 if(g->focus) focus_marks(fb, g);
 hud(fb, g);
 if(g->banner_t > 20 && !g->dialogue){
  const char *name = world_room_names[g->room < ARELIA_ROOMS ? g->room : 0];
  int w = r3d_text_width(name, 2);
  dim_rect(fb, 0, 42, R3D_W, 40);
  r3d_rect(fb, 0, 42, R3D_W, 1, UI_GOLD); r3d_rect(fb, 0, 81, R3D_W, 1, UI_GOLD);
  outline_text(fb, (R3D_W - w) / 2, 48, name, gold_ramp, 6, 2);
  center_text(fb, 70, world_room_regio[g->room < ARELIA_ROOMS ? g->room : 0], UI_TEXT, 1);
  panel(fb, R3D_W - 80, 92, 76, 48);
  city_plan(fb, g, R3D_W - 77, 96, 5, 0);
 }
 if(g->action == ACT_TIBIA) tibia_staff(fb, g);
 if(g->dialogue) dialogue_box(fb, g);
}
