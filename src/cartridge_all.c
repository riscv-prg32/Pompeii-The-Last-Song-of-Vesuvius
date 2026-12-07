/* Single translation unit required by the PRG32 build-cartridge command. */
/* The cartridge builder compiles at -Os. The 3D renderer alone is built at
 * -O2: walking runs at 14-16.6 instead of 11-13 frames per second on an
 * ESP32-C6 (measured 2026-12-07); the whole cartridge at -O2 does not fit the
 * Store's 64 KiB package. no-tree-loop-distribute-patterns keeps GCC from
 * turning loops into memset/memmove/strlen calls: a cartridge has no C library
 * to link them from. */
#pragma GCC push_options
#pragma GCC optimize ("O2", "no-tree-loop-distribute-patterns")
#include "r3d.c"
#pragma GCC pop_options
#include "world.c"
#include "game.c"
#include "render.c"
#include "music.c"
#include "present.c"
#include "prg32_cartridge.c"
