# Changelog

## 2.2.1, 2026-12-07: faster on the ESP32-C6

- `src/cartridge_all.c` compiles the 3D renderer (`r3d.c`) at `-O2` (the PRG32 cartridge builder uses `-Os`), with
  `no-tree-loop-distribute-patterns` so that GCC does not turn loops into `memset`, `memmove` or `strlen` calls,
  which a cartridge cannot link. The whole cartridge at `-O2` (57,960 bytes of code) did not fit the Store's 64 KiB
  package.
- Measured on an ESP32-C6 `pcb1` board with PRG32 firmware `development` of 2026-12-07 (asynchronous display flush),
  the same walking script for both versions, frame rate every 2 s: 14-16.6 frames per second instead of 11-13 for
  2.2.0.
- Code 49,172 bytes (was 47,752), `mem_size` 119,052 of 131,072 bytes; Store package 65,436 bytes, 100 bytes under
  the limit. Game, maps, music and saves are unchanged; `make test` (regression and full playthrough) passes.

## 2.2.0, 2026-11-15: from the walls to the shore

- **Store id:** the cartridge is now `org.riscv-prg32.pompeii` (was `org.riscv-prg32.pompeii-the-last-song-of-vesuvius`). The Store will list it as a new cartridge.
- **Ten districts** (`src/world.c`), three of them new and one rebuilt:
  - the **House of the Faun** (Regio VI): crossed from its great rear peristyle, past the exedra of the battle mosaic and the Ionic peristyle, to the atrium where the bronze dancing faun stands in the impluvium. It lies between the House of the Vettii and the Forum.
  - **Porta Marina**, rebuilt as Via Marina between the Temple of Apollo's portico and the Temple of Venus's terrace, down to the vaulted gate in the west wall. The Sibyl's seal now holds the gate itself.
  - the **Suburban Baths**, outside the walls under the gate: changing rooms, the heated pool, bath halls and a terrace garden.
  - the **Sarno shore**: the beach of AD 79 at the river mouth, about 1 km west-south-west of Porta Marina, with dune pines, the river port's warehouses, a bridge, the pier and the boats. The ending now plays here.

  Three new citizens (Aulus, Nonia, Sabinus) bring the rescues to ten, each trapped by fallen masonry.
- **Real geography:** the districts are placed on a 10 m grid from the coordinates of their buildings. These include the House of the Vettii, the House of the Faun, the Amphitheatre, the Temple of Apollo, the Suburban Baths and the Villa of the Mysteries. The amphitheatre now sits at the city's east end, at the latitude of Regio VI, as on the real plan.
- **A new city plan:**
  - the plan is drawn to scale, with a 500 m bar and a north arrow;
  - it shows the lava spur the city stands on, about 40 m above the sea, with hachured cliffs where it falls to the south and west;
  - it shows the walls and seven gates, the main streets and roads, the Villa of the Mysteries, the cultivated plain, the Sarno and the shoreline of AD 79;
  - Vesuvius sits at the northern edge, 8 km to the north-north-west;
  - the districts are numbered, with a key that marks the rescues and the current district.

  `tools/regression_test.c` checks the topography:
  - districts 1-8 lie inside the walls and the last two outside;
  - the walls stand on the plateau, and the plateau stands back from the sea;
  - everything lies east of the shoreline;
  - the shore district is 800-1,100 m west-south-west of Porta Marina, within 200 m of the beach;
  - the Sarno reaches the sea.
- **A soundtrack that follows the action:**
  - `game_mood()` reports CALM, DANGER, COMBAT, PERIL or QUIET every frame.
  - Each voice of the score carries a mask of the moods it plays in.
  - A chase brings the drums in. A fight speeds the tempo up and fills the drums with sixteenth hats.
  - Low health drops lead and comping, leaving bass, pad and a slower heartbeat kick.
  - The city plan and conversations hush the band to bass, pad and arpeggio.
  - A new theme, *The Sea Road* (G minor), plays outside the walls. The four route themes now cover the streets, the high town, the flight through the gate and the road to the sea.
- **Rendering:** per-district floor kinds (a sand beach with volcanic grains), the dancing faun statue, styles for the new districts, and a shore whose sand and sea run on past the map's edges.
- **Lapilli** now fall from the Forum to the sea, faster as the shore nears. Tremors are scaled for ten districts.
- **State:** `AreliaGame` is 276 bytes. `rescued` is 16 bits wide, and a new `mood` byte holds the music's mood. `tools/autoplay.py` mirrors the layout and approaches the seal from inside the gate.
- **Preview:** `scripts/qemu_preview.py --video` now cuts a 60 s montage from one real QEMU playthrough. It shows the title, the House of the Faun, a fight in the Forum, the city plan, the seal, the Suburban Baths, the shore and the ending. Each shot keeps the audio QEMU played at that moment. The run reached the ending (1,253 inputs, 335.8 s of play); the Store screenshot is its Forum frame at 21 s.
- **Size:** each Store image is about 64.0 KB (1,520 bytes free in the 64 KiB slot); executable RAM is 117,632 bytes.
- **QEMU harness fix:** the video recorder stopped and resumed the VM for every capture, 15 times a second. That could stall the firmware's audio stream, and with it the game, which is why the 2.0.0 preview run never reached the ending. The recorder now reads the framebuffer without pausing the VM, and only while a shot is recording. `--map-room` picks the district where the montage opens the city plan.

## 2.1.0, 2026-11-12: seven districts of Pompeii

- **Seven districts on the real plan of Pompeii** (`src/world.c`): the Amphitheatre, Via dell'Abbondanza, the Stabian Baths, the Castellum Aquae, the House of the Vettii, the Forum and Porta Marina, in place of the four invented districts. All share one north, with Vesuvius to the north-north-west and the sea to the west; each exit lies on the edge that faces the next district, and `tools/regression_test.c` checks this against the city plan. Three new citizens (Asellina, Sextus, Priscus) bring the rescues to seven.
- **City plan:** START in play opens a parchment plan of the walls and districts with Drusilia's position; each district opens with its name, its regio and a small plan.
- **Native-resolution interface:** the HUD now draws at 320x200 pixel for pixel instead of on a 2x2 grid. A proportional 5x9 font with descenders (`tools/gen_font.py`, `src/font_table.h`) replaces the 3x5 font; large titles use EPX smoothing. New icons, translucent panels, a Greek-key border and mixed-case dialogue with name tabs.
- **3D graphics:** octagonal columns, umbrella pines, amphorae, millstones, fountains, stepped arena seats, counters and warehouses; decorated walls; district floors (sand, cocciopesto, travertine, basalt paving, mosaic, grass, pier); horizon hills, the bay and a puffier plume with lava and lightning; eight interpolated eruption phases; camera tremors; more detailed models for Drusilia, looters, the seal, gates and the boat.
- **SID-like stereo sound:** 24 synth instruments in the cartridge's AUDIO block and a pattern/order tracker (`tools/build_audio.py`, `src/gen/music.inc`, `src/music.c`) with pulse-width and filter sweeps, ping-pong panning and drums that come in when looters attack. Six songs, seventeen positional effects (tremor from Vesuvius, lapilli whistle and impact), and a two-pipe stereo tibia. The tracker design is adapted from the sibling MIT project Azzurra's Pro Tennis Challenge.
- **The protagonist is renamed from Livia to Drusilia.**
- **Pickups:** keys and amphorae are collected within 150 units (0.6 cells) instead of 110, so a stride can no longer step over them.
- **Build:** the cartridge carries an AUDIO block (`audio_plus` optional feature); the package limit is the 128 KiB cartridge maximum. Executable RAM is 113,016 bytes; `AreliaGame` is 268 bytes.
- **Bot:** `tools/autoplay.py` handles the seven districts, lines up with cell centres at corners and opens the seal before crossing Porta Marina. `scripts/qemu_preview.py` waits for the new title district and gained `--trace`.

## 2.0.0, 2026-11-11: the 3D remake

The game is rebuilt as a third-person 3D action-adventure in the spirit of the late 1990s. The setting, the four districts, the four citizens, the tibia and the historical outcome are unchanged. Every model, map, melody and line of text is original.

- **Fixed-point 3D renderer** (`src/r3d.c`, `src/render.c`):
  - camera with yaw and pitch, five-plane frustum clipping, subpixel convex fill, painter's ordering;
  - floor casting with per-material textures and distance fog;
  - a sky gradient with Vesuvius and its growing plume placed by azimuth;
  - extruded walls, columns, statue bases and tombs;
  - animated low-poly Livia, looters, citizens, rubble, altar, seal, gates, boat and pickups, with blob shadows.
- **Frame and palette:** the scene renders at native 320x200, with the HUD on a 2x2-pixel grid, and uses a 256-colour palette (`material*16 + light*4 + fog`) that darkens district by district.
- **New districts** (`src/world.c`): 16x20-cell 3D maps of the Forum (colonnades, statue, mosaic), the Painted Villa (garden, impluvium atrium, mosaic rooms), the Waterworks (channels, bridges, the Sibyl's island) and the Road to the Sea (tombs, seal, pier).
- **New play:**
  - camera-relative movement with a follow camera that pulls in and rises near walls;
  - **L** focus with letterbox bars and a target marker, plus circle-strafing;
  - **R** dodge roll with invulnerability frames;
  - **B** context action with an on-screen prompt;
  - **C** raises the tibia, which plays five notes;
  - a six-note Sibyl's song learned at the altar and played to sink the seal;
  - looters that chase, wind up, swing, stagger and fall;
  - health in amphora halves with pickups;
  - lapilli with growing shadows on the coast road;
  - a dialogue box with typewriter text and speaker names;
  - district banners, an orbiting title camera and a pier ending that turns to the mountain.
- **Controller contract change:** C, L and R are now used (tibia, focus, roll). AGENTS.md, the README, the colophon and `tools/control_test.c` were updated together.
- **Audio:** new title, exploration, defeat and ending themes. Every game event now has a multi-note phrase. Tibia notes have their own sustained channel (D4 F4 A4 D5 C5), and the music rests while the tibia is raised.
- **Presenter:** it keeps one hash per row instead of a 4-bit shadow of the frame, and resends only changed rows as runs. It is invalidated on palette changes and resyncs every 300 frames.
- **Memory:** RAM use fell from 108,484 to 96,884 bytes, even though the frame is now 256-colour.
- **Bot:** `tools/autoplay.py` rewritten. It parses the maps, plans with BFS and steers relative to the camera, using focus and strike, the tibia song and the pier. The QEMU harness holds directions and sends C/L/R.
- **Tests:** all host tests rewritten for the new mechanics. They add a 20,000-frame random-input smoke run and a renderer bounds check from many camera positions in every district.
- **Cartridge without libc:** `memmove` was added to the shim, and `memcpy` is defined in the cartridge bridge.
- QEMU at 320x200: boot in 10.6 s, 30.3 updates/s, title to ending in 143.6 s (559 bot inputs) with no faults. The 60 s `assets/store/preview.mp4` was re-recorded from QEMU with its audio.
- ESP32-C6 hardware execution, including its 3D frame rate, remains unverified.

## Milestone 11 — District art and eruption

- Added distinct procedural architectural treatments for all four districts.
- Added original named rescue dialogue for Marcus, Flavia, Felix and Tullia.
- Added staged eruption overlay and post-victory animation with a resettable counter.
- Added deterministic eruption regression test and refreshed renderer screenshots.
- Rebuilt portable PRG32 cartridge: 13,528 bytes (10.3% of 128 KiB).
- Firmware/QEMU runtime execution remains unverified.

## 1.0.0 (Milestone 14), 2026-11-11: tested on PRG32 QEMU, Store release

First run on the PRG32 v1.8 QEMU firmware. Fixes for the problems that run and a code review found:

- **Unwinnable game fixed.** The Waterworks rubble was placed on Felix's tile, so the citizen vanished and the ending could never be reached. Each district's rubble now comes from a per-district table and sits beside its citizen.
- **Position-independent cartridge.** The map, room-name and message tables were arrays of pointers, which put 67 absolute `R_RISCV_32` relocations in `.rodata`. Portable images have no relocations and each host loads them at a different address, so the cartridge only worked at 0x40800000. The tables are now fixed-size arrays; `tools/check_relocatable.py` proves that images linked at two addresses are identical.
- District banners were off by one (the Villa announced "THE WATERWORKS").
- The 3x5 font had blank glyphs for 5-9 and '/', so the title read "POMPEII AD".
- The tibia melody announced "THE STONE ARCH OPENS"; it now says "THE SIBYL HEARS. RUN TO THE SEA", and opening an arch with a key shows that message instead.
- Citizens and looters block movement: walking toward one turns Livia to face it, which makes B (rescue) and A (strike) reliable.
- Audio: the v1.8 mixer applies a note's volume twice, so volumes of 80-100 played at about 10-15%. Raised to 170-240; QEMU peak level went from 835 to 3,841. Added an original in-game ostinato (D dorian), so exploration is no longer silent. Note lengths now use the 30 Hz update rate.
- New `tools/autoplay.py`: a bot that plays the whole game with button presses. It runs in `make test` against the host build and drives QEMU through `scripts/qemu_preview.py` (`make qemu`, `make preview`).
- New `tools/regression_test.c` covering every fix above.
- QEMU results: boot in 10.5 s, 30.1 updates/s, title to ending in 29.3 s with no faults. The 60 s `assets/store/preview.mp4` was recorded from QEMU with its audio.
- Store release: `metadata/`, `assets/store/` (icon, QEMU screenshot, preview), `scripts/build.sh` (esp32c6 + qemu variants), `scripts/pack-store-bundle.sh` and `tools/validate_bundle.py`. `dist/pompeii-1.0.0-store.zip` is validated with CartridgeStore's own ingestion code, including the preview video. It has not been submitted.
- Cartridges: 19,238 bytes with the Store trailer; 108,484 bytes of executable RAM (128 KiB profile). The builds are byte-reproducible. `dist/pompeii.prg32` is replaced by the per-architecture files.
- ESP32-C6 hardware execution remains unverified.

## Milestone 13 — 2026-11-10 — PRG32 v1.8 integration

- Added `src/present.c`: a diff-based presenter that sends only changed runs to the persistent PRG32 indexed framebuffer (0.5% of the full-frame rect calls in the host test), with resync every 600 frames.
- Replaced the 16-entry Hz-to-MIDI table with integer equal-tempered conversion; F4 and C3 notes now play at the correct pitch.
- Shared sound-effect tables (`arelia_sfx`) between the PRG32 bridge and the host adapter; SFX durations now match on both.
- Published the district and rescue status to the PRG32 game-info band.
- Added `tools/present_test.c` and `tools/status_test.c`; the build now passes `--cart-ram-kib 128` explicitly.
- Rebuilt with riscv32-esp-elf-gcc 14.2.0 against PRG32 v1.8.0: 11,596 bytes, 107,860 bytes of executable RAM.
- Renderer output is unchanged (screenshots are byte-identical). QEMU/ESP32-C6 runtime remains unverified.

## Milestone 10 — 2026-11-10

- Persist bronze-key collection when moving between districts.
- Persist defeated enemies when returning to a district.
- Add host regression tests for room transitions, key persistence, enemy persistence, and new-game reset.
- Rebuild the experimental PRG32 cartridge (10,284 bytes).
- Runtime execution on QEMU or ESP32-C6 remains unverified.

## Milestone 9

- Map A to attack, B to interact, and START to Select.

## Milestone 12
- Introduced attack-cleared rubble barriers for citizen rescue in three districts.
- Persisted cleared rubble per district across room transitions.
- Added automated hazard rescue and persistence regression test.
- Regenerated screenshots and packaged a 13,708-byte portable cartridge.
