# Pompeii: The Last Song of Vesuvius

[![Host C tests](https://img.shields.io/badge/host%20tests-passing-brightgreen)](#build-and-test) [![QEMU](https://img.shields.io/badge/PRG32%20QEMU-played%20to%20the%20end-brightgreen)](#qemu) [![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE) [![PRG32](https://img.shields.io/badge/PRG32-v1.8%20portable-orange)](https://github.com/riscv-prg32/PRG32)

**An original 3D historical-fantasy action-adventure for the PRG32 educational RISC-V console.** Pompeii, AD 79: apprentice instrument maker Drusilia crosses ten districts of the shaking city and its shore, laid out on the real plan, and leads its citizens to the sea as Vesuvius awakens. A fictional Sibyl's song, played on the Roman *tibia* (double pipe), sinks the stone seal on the road to the boats. The eruption cannot be prevented.

The game plays like the third-person 3D adventures of the late 1990s. A camera follows Drusilia, she can lock on to a target, roll out of the way, use a context button and play songs on an instrument. All of it runs on a fixed-point software 3D renderer written for a 160 MHz RV32IMC with no FPU.

> **Status:** Version 2.2.1 (2.2.0 with its 3D renderer built at -O2, about a fifth faster on the ESP32-C6): ten districts on the real plan of Pompeii, from the Amphitheatre out through Porta Marina to the shore of AD 79. A city plan drawn to scale with its topography and the ancient coastline. A SID-like stereo score that follows the action. Store id `org.riscv-prg32.pompeii`. The host tests and the full button-only playthrough pass. On the PRG32 v1.8 **QEMU** firmware the cartridge boots, runs at 30.3 game updates per second, and the automated player has played it from the title to the ending, rescuing all ten citizens ([evidence](docs/qemu/)). On an **ESP32-C6** `pcb1` board with PRG32 firmware `development` of 2026-12-07 it walks at 14-16.6 frames per second (see the [changelog](CHANGELOG.md)). A Cartridge Store bundle has been built and validated with the Store's own ingestion code. It has not been submitted.

## Preview

[`assets/store/preview.mp4`](assets/store/preview.mp4) is a 60-second montage of one playthrough of the cartridge on PRG32 QEMU, with the firmware's own audio. It shows the title, the House of the Faun, a fight in the Forum, the city plan, the seal in Porta Marina's gate, the Suburban Baths, the Sarno shore and the ending. Each shot keeps the sound QEMU played at that moment, so the music can be heard changing with the action. Every frame and sound comes from the emulator, not from concept art.

| Title (QEMU) | House of the Faun (QEMU) |
|:--:|:--:|
| ![Title screen captured from PRG32 QEMU](docs/qemu/title.png) | ![House of the Faun](docs/qemu/room5_saved6.png) |
| **Porta Marina (QEMU)** | **Ending at the Sarno shore (QEMU)** |
| ![Porta Marina](docs/qemu/room7_saved8.png) | ![Ending: the boats pull away](docs/qemu/ending.png) |

These captures come from the host build: `make screenshots` calls `game_render()` on constructed game states.

| Title | The Amphitheatre | Via dell'Abbondanza |
|:--:|:--:|:--:|
| ![Title](docs/screenshots/title.png) | ![Amphitheatre](docs/screenshots/amphitheatre.png) | ![Via dell'Abbondanza](docs/screenshots/abbondanza.png) |
| **Stabian Baths** | **Tibia at the Castellum Aquae** | **House of the Vettii** |
| ![Stabian Baths](docs/screenshots/baths.png) | ![Tibia](docs/screenshots/tibia.png) | ![House of the Vettii](docs/screenshots/vettii.png) |
| **House of the Faun** | **The Forum** | **Porta Marina and the seal** |
| ![House of the Faun](docs/screenshots/faun.png) | ![Forum](docs/screenshots/forum.png) | ![Porta Marina](docs/screenshots/marina.png) |
| **Suburban Baths** | **The Sarno shore** | **City plan (START)** |
| ![Suburban Baths](docs/screenshots/suburban.png) | ![The Sarno shore](docs/screenshots/shore.png) | ![City plan](docs/screenshots/map.png) |
| **Dialogue** | **Ending** | |
| ![Dialogue](docs/screenshots/dialogue.png) | ![Ending](docs/screenshots/ending.png) | |

## Gameplay

- **Ten 3D districts on the real city plan**, with one shared north: Vesuvius always stands to the north-north-west and the sea lies to the west-south-west. The districts were placed from the coordinates of their buildings. The route:
  - from the **Amphitheatre** (Regio II) west along **Via dell'Abbondanza** to the **Stabian Baths**;
  - north up Via Stabiana to the **Castellum Aquae** by Porta Vesuvio;
  - west to the **House of the Vettii**, then south through the **House of the Faun** (the bronze dancing faun in its atrium) to the **Forum**;
  - west down Via Marina to the vaulted gate of **Porta Marina**;
  - out of the walls past the **Suburban Baths**, and across the plain to the **Sarno shore**, the beach of AD 79 about 1 km west-south-west of the gate, where the boats wait.

  Each exit lies on the edge that faces the next district.
- Each district has its own architecture and floor: the arena's sand and stepped seats, bakeries with lava millstones and street fountains, bath halls and a palaestra pool, the water tower, a peristyle garden with frescoes, the Forum's travertine and temple, and the harbour gate with its warehouses. The sky darkens, tremors shake the camera and ash falls as the eruption advances.
- **Rescue** Marcus, Asellina, Felix, Sextus, Flavia, Aulus, Priscus, Tullia, Nonia and Sabinus with **B**. From the second district on, fallen masonry traps the citizen; break it with **A** first.
- **City plan:** press **START** in play to open a plan of Pompeii and its coastal plain, drawn to scale (500 m bar, north arrow). It shows the lava spur the city stands on, with its cliffs to the south and west, the walls and seven gates, the main streets, the Villa of the Mysteries, the Sarno, the shoreline of AD 79 and Vesuvius 8 km to the north-north-west. The ten districts are numbered with a key, along with the route walked so far and where Drusilia stands. Each new district also shows its name, its regio and a small plan.
- **Looters:** they wind up a club before swinging. Press **L** to focus, which brings letterbox bars and a gold marker. Strike with **A**, and dodge with **R**. Defeated looters sometimes drop an amphora that restores health.
- **Keys:** bronze keys open the locked gates of the Amphitheatre, Via dell'Abbondanza, the House of the Vettii and the Forum.
- **The Sibyl's song:** read the Sibyl's altar at the Castellum Aquae with **B** and the tibia rises. Play **UP LEFT RIGHT UP LEFT RIGHT** to learn the song. In the gate of Porta Marina, raise the tibia with **C** in front of the stone seal and play the song again to sink it.
- **Lapilli** fall from the Forum to the sea, faster as Drusilia nears the shore: listen for their whistle, watch for their growing shadows and roll.
- **The pier:** with everyone saved, walk onto the pier. The boats pull away and the camera turns to the mountain.
- **Persistence:** keys, gates, rubble, defeated looters, rescues and the seal stay as you left them across districts. Defeat keeps that progress and returns Drusilia to the district entrance.

### Controls

| Control | Function |
|---|---|
| D-pad | Move relative to the camera; circle the target while focused; tibia notes |
| **A** | Strike; advance dialogue |
| **B** | Context action: rescue, read, check (the HUD shows which); lower the tibia |
| **C** | Raise the tibia (notes: UP, LEFT, RIGHT, DOWN, A) |
| **L** | Focus on the nearest looter or object; with nothing near, recenter the camera |
| **R** | Dodge roll |
| **START** | Start; open and close the city plan in play; rise again after defeat; new game after the ending |

On PRG32 QEMU the keyboard maps:
- w/a/s/d to the D-pad
- z to A, x to B, k to C
- q to L, e to R
- Enter to START

## How the 3D works

- **Scale:** the scene and the interface both render at the viewport's native 320x200 in 8-bit indexed colour, pixel for pixel. Text uses a proportional 5x9 font with descenders (`src/font_table.h`, generated by `tools/gen_font.py`); titles are enlarged with EPX smoothing rather than blocky pixel doubling. The HUD draws amphora, key and citizen icons, translucent panels and a Greek-key border.
- **Fixed point:** world coordinates are Q8 (256 per map cell) and trigonometry is Q14 from a quarter-sine table. There is no floating point and no 64-bit arithmetic: portable cartridges link without libgcc.
- **Drawing order:**
  1. a per-row sky gradient, with Vesuvius and its plume placed by azimuth;
  2. a perspective floor drawn by per-row floor casting, with texture and fog by material;
  3. walls, columns, blocks, low-poly characters and props, sorted far to near (painter's algorithm) and clipped against the view frustum in camera space.
- **Models:** octagonal columns, umbrella pines, amphorae and millstones are turned shapes; walls carry panels, shop fronts and cornices.
- **Palette:** 256 colours, laid out as `material * 16 + light * 4 + fog`, with a fixed interface ramp at 240-255. Eight eruption phases are interpolated from five keyframes, so each district is darker and redder than the one before.
- **Presenter:** a full copy of the frame would not fit in RAM, so the presenter keeps a 32-bit hash per row instead (800 bytes). It resends only the rows that changed, as runs of equal colour, and does a full resync every 300 frames.

## Sound

The score plays on the PRG32 SID-like synthesizer in stereo. `tools/build_audio.py` writes 24 instruments to `audio/audio.json`: pulse leads with pulse-width sweeps, filtered pads, bass, arpeggio, drums and the tibia. The SDK packs them into the cartridge's AUDIO block. The same script writes the score to `src/gen/music.inc`: seven songs as 16-step patterns with per-bar transposition, played by `src/music.c` on six voices.

**The soundtrack follows the game.** Each part of the route has its theme:
- *Bread and Games* in the eastern streets;
- *Ash on the Aqueduct* in the high town of Regio VI;
- *Flight to the Sea* from the Forum through Porta Marina;
- *The Sea Road* outside the walls, down to the Sarno.

Every voice carries a mask of the moods it plays in, and `game_mood()` reads the mood from the action every frame:

| Mood | When | What the band does |
|---|---|---|
| Calm | exploring | the band without drums (except in the flight) |
| Danger | a looter gives chase | the drums come in |
| Combat | a looter winds up or swings, or a fight is locked with L | the tempo quickens and sixteenth hats fill the drums |
| Peril | two halves of health or fewer | lead and comping drop out; bass, pad and a slower heartbeat kick |
| Quiet | the city plan or a conversation | bass, pad and arpeggio only |

The title, defeat and ending have their own pieces. The tibia silences the band and plays two pipes an octave apart, panned left and right. Seventeen effects (tremor, lapilli whistle and impact, strikes, rescue, doors, the map) play on two more channels, panned toward their source; the tremor comes from Vesuvius.

## Build and test

**Host tests:** C99 compiler, `make`, Python 3.

```sh
make test
```

Ten C test programs cover:
- the controller contract
- dialogue, the altar and the seal
- rescue hazards
- room persistence through the real exits
- the eruption and ending
- audio phrases and music, including the mood-driven arrangement and tempo
- the presenter
- the status band
- level data and city-plan topography invariants (districts inside or outside the walls, everything east of the AD 79 shoreline, the shore about 1 km from Porta Marina)
- a 20,000-frame random-input smoke run, plus a renderer bounds check from many camera positions in every district

`make test` also runs a **full playthrough** with `tools/autoplay.py`. This bot finishes the game from the title with button presses only, against the host build through `ctypes`. It parses the maps from `src/world.c`, plans a path, and presses the D-pad direction that the current camera turns into the heading it wants.

```sh
make screenshots
```

This writes native 320x200 PPM frames from the real renderer to `docs/screenshots/`. Convert them to PNG with Pillow or ImageMagick.

### PRG32 cartridges

The [PRG32 SDK](https://github.com/riscv-prg32/PRG32) is **not included**. Clone it next to this repository and install its Python requirements and Espressif's `riscv32-esp-elf` toolchain:

```sh
git clone https://github.com/riscv-prg32/PRG32.git ../PRG32
make cartridge PRG32_ROOT=../PRG32
```

`scripts/build.sh` does five things:
1. It regenerates the score and packs the AUDIO block with the SDK's `tools/prg32audio_pack.py`.
2. It proves the image is **position independent** with `tools/check_relocatable.py`.
3. It builds `dist/pompeii-esp32c6.prg32` and `dist/pompeii-qemu.prg32` with `--portable --entry-prefix arelia`. The `arelia` prefix is an internal ABI name. `audio` and `audio_plus` are optional features.
4. It attaches the Store metadata, icon, screenshot and colophon.
5. It writes `dist/SHA256SUMS`.

Each image is about 65.4 KB with its AUDIO block and Store trailer (100 bytes free in the Store's rebuild), within both the 64 KiB Store slot and the 128 KiB cartridge maximum. The cartridge needs **119,052 bytes of executable RAM**, so it uses the SDK's default 128 KiB profile. The committed cartridges were built with `riscv32-esp-elf-gcc` 14.2.0 against PRG32 v1.8.1.

### QEMU

```sh
make qemu PRG32_ROOT=../PRG32
make preview PRG32_ROOT=../PRG32
```

`scripts/qemu_preview.py`:
1. Works on a temporary copy of the PRG32 QEMU flash image.
2. Boots the firmware, leaving PRG32 SETUP with B if needed.
3. Uploads the cartridge.
4. Plays with the same bot as the host test. The bot reads the game state from guest RAM through QMP and answers with UART key presses only. It holds directions by repeating keys inside the firmware's 120 ms hold window.

It writes captures, `audio.wav` and `run.json`; `make preview` also writes the 60 s `preview.mp4`.

Measured on 2026-11-15 (see [`docs/qemu/smoke-run.json`](docs/qemu/smoke-run.json)):

- Boot to title in 10.5 s.
- **30.3 game updates per second** with the full 3D scene (the firmware's 30 fps target), so QEMU shows no slowdown.
- The bot reached the ending after 1,297 inputs and 328.3 s of play. It crossed all ten districts from the Amphitheatre to the Sarno shore, rescued all ten citizens, and learned and played the song. The console log shows no faults.
- QEMU speed says nothing about ESP32-C6 speed. A moving frame sends about 2,700 one-row runs to the display, and the hardware frame rate has not been measured.

### Cartridge Store

```sh
make store PRG32_ROOT=../PRG32
```

This packs `dist/pompeii-2.2.1-store.zip`, which holds the manifest, icon, splash, `preview.mp4` and both cartridges. When `../CartridgeStore` is available, it validates the bundle with CartridgeStore's own `_prepare_bundle()` and `_bundle_preview()`. See [docs/store_publishing.md](docs/store_publishing.md). Submitting is an authenticated, human-approved step, and no script here does it.

## Repository layout

```text
src/                 game logic, world data, 3D rasterizer, renderer, music, presenter, PRG32 bridge
sdk/string.h         minimal freestanding C shim
tools/               host tests, autoplay bot, trig, font and audio generators, relocation check, Store art and bundle validation
scripts/             cartridge build, QEMU playthrough and video, Store bundle packing
metadata/            Store metadata and colophon (single source of truth)
assets/store/        icon, screenshot and 60 s preview video
audio/               generated SID-like instrument set (audio.json)
docs/screenshots/    host renderer captures
docs/qemu/           PRG32 QEMU captures and run reports
dist/                cartridges, Store bundle and checksums
AGENTS.md            instructions for coding agents
STORY.md             setting, mechanics and narrative constraints
```

## For contributors and coding agents

Read [AGENTS.md](AGENTS.md) before making changes. Keep `make test` green, including the playthrough. Re-run `make qemu` after engine or bridge changes. Never claim ESP32-C6 hardware validation without a recorded run.

## Historical and IP notes

The story is original. It draws on ancient Roman life, Pompeii's archaeological context, and the atmosphere of Edward Bulwer-Lytton's public-domain 1834 novel *The Last Days of Pompeii*. The game's structure is inspired by a genre, the third-person 3D action-adventure. It uses no characters, names, models, melodies, symbols, interface or dialogue from any existing game. The magic is fictional, while the *tibia* is a real Roman wind instrument. The game deliberately does not give a precise date for the AD 79 eruption. See [STORY.md](STORY.md).

## License

MIT; see [LICENSE](LICENSE). The license covers this repository's original work. Third-party tools and the external PRG32 SDK keep their own licenses.

## History

See [CHANGELOG.md](CHANGELOG.md). Version 2.2.0 adds the House of the Faun, Porta Marina's gate, the Suburban Baths and the Sarno shore, a city plan with its topography and the ancient coastline, a soundtrack that follows the action, and the Store id `org.riscv-prg32.pompeii`. Version 2.1.0 spread the game over seven districts on the real plan of Pompeii, with a native-resolution interface and SID-like stereo sound. Version 2.0.0 rebuilt the game in 3D. Version 1.0.0 was the top-down game that was first run on QEMU.
