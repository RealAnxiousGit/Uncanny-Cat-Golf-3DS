# Uncanny Cat Golf 3DS

A Nintendo 3DS port of [Uncanny Cat Golf](https://slappyhappy2000.itch.io/uncanny-cat-golf) by SH2K (SlappyHappy2000), Haze Weathers, mbx8rt, Penny Rigate, greenhead352, bibizu and the rest of the Canny Crew.

**This repository contains no part of the game.** No art, music, sounds, levels or text. Everything the 3DS build shows or plays is converted at build time from the game's own source download on itch.io, which you get yourself.

Status: **v1.0.2** — full main game playable on New 3DS and Old 3DS (113 levels across Worlds 0–6, Playthroughs & 15 Modifiers, Endless Shuffle, Summer Villa, Bort Bash, and self-contained `.3dsx` + `.cia`).

## What's new in v1.0.2

- **Rest Stop (`1-18`) Peak & Cross-World Object Caps**: Raised `MAX_COINS` (`64 -> 200`), `MAX_BODIES` (`64 -> 192`), `MAX_GHOSTS` (`8 -> 32`), `MAX_PADS` (`16 -> 40`), `MAX_KEYS` (`12 -> 32`), `MAX_PORTALS` (`8 -> 16`), and `MAX_HGOALS` (`8 -> 32`) so `1-18` (160 coins) and dense W4–W6 levels load every object, and updated coin popups to show the actual ascending combo score (`+50`, `+55`, `+60`...).
- **Dedicated Horse Jumpscare**: Generated `gfx/horse_jumpscare.t3x` (`512x512` from `costume_horse.png`) and updated `draw_jumpscare()` to display the Horse jumpscare full-screen on `DEATH_HORSE` instead of falling back to Uncanny.
- **Chuckle Coaster (`3-18`) Kart Containment**: Locked the cat inside the kart's collision bounds once `coaster_started` triggers and added a visual kart rim indicator so you can no longer dodge freely off the kart.
- **Bring a Light (`3-10`) Ash Baby Jumpscare**: Generated missing `gfx/ashbaby.t3x`, matched Godot's `!MOD_EASY` gate on `ZONE_ASHBABY`, and fixed `draw_ashbaby()` alpha multiplication via `C2D_AlphaImageTint`.
- **`2-10` Wall Bounce & Seam Physics**: Tightened corner-tie normal averaging in `physics.c` strictly to true bevel ties and merged contiguous rectangular `TileMapLayer` polygons in `tools/convert/levels.py` (`_merge_tile_polys`), eliminating upward seam bounces in chutes.
- **First-Interaction SFX Preloading & Modifier Audio**: Expanded `PRELOAD_Q` (`64 -> 128`), preloaded coaster/alarm/siren/missile gimmick SFX plus the active costume's `ghost_sfx`, fixed `Burst` (`collectibles/boost.ogg`) and `Missiles` (`modifier/missile_ding.ogg`, `modifier/missile_boom.ogg`) SFX paths, included all 6 minigame tracks (`music/minigames/*.ogg`) needed by Sound Test, merged Endless Shuffle `E_00`–`E_09` tile polygons (`E_08`: `4352 -> 47`), and raised the New 3DS SFX cache cap to `28 MB` (vs `8 MB` on Old 3DS) via `APT_CheckNew3DS`.

## What's new in v1.0.1

- **Jumpscare Audio Fix**: Fixed costume-to-ghost jumpscare SFX mapping (`costumes.txt`), added LRU linear-heap SFX eviction so jumpscares never fail to load under tight memory, and wired `horseJumpscare.ogg` for World 5 boss deaths.
- **Four Leaf Marathon (`3-11`) Physics & 60 FPS**: Added symmetric corner normal averaging in `physics.c`, a 32×32 static spatial grid for collision queries, exact `10.0` JumpPad radius, and `jump_death_buffer = 5`.
- **Horse Warning (`5-3`)**: Implemented `PS_WINFAKE` Fake Stage Clear -> `EMERGENCY BROADCAST!!!` sequence and `PROG_NORMAL` level progression so `5-3` no longer hangs in the hole.
- **Missing Backgrounds & Texture RAM**: Raised CIA linear heap to `124MB` (`meta/cia.rsf`), capped oversized level/tile sheets to 512×512 with `rgba4` overlays/tiles + OOM audio eviction, and added baking for `VideoStreamPlayer` (`3-4` pipes), `TextureRect`/`earthbound.gdshader` (World 6), `ColorRect` (`endless_grid_bg`), and `Parallax2D`/`ParallaxLayer`.
- **World 2 Lighting**: Fixed `BakedLight2D` `SubViewport` filtering (preventing `CombinedLights` leaks) and replaced raw additive light drawing with Godot's `base_rgb * light_map` accumulation.
- **Moving Jump Pads & Portals**: Exported `AnimationPlayer` `:position` tracks (`TRACK_JUMPPAD`, `TRACK_PORTAL`, `TRACK_GOAL`) so `2-16` Trickshot, `5-15`, and `P-15` animate properly.
- **Chuckle Coaster (`3-18`)**: Fixed OOM black screen, baked sky/hills backdrop, added dynamic scrolling rails, lane warning indicators + SFX, coin counter, and top HUD author shrink-to-fit.
- **Stylus-First UI, Upgraded CIA Banner & Cleanup**: Generous tap targets and touch navigation/scrolling across all menus, upgraded `Banner1` artwork and 2.9s golf-sequence jingle, and removed the "Oops" screen.

## Features (v1.0.0)

- **All 113 levels (Worlds 0–6 + W3–W6 special scenes)**: 3-18 roller coaster, 5-16 wizard spells, 5-18 golden tee & ending, P-15 vertical scroll, 2-17 slot machine, portals, nukes, prism gates, horse boss, metronome layers.
- **Title Screen & Attract Mode**: animated title, splash lines, and idle attract demos.
- **Playthroughs & Modifiers**: 6 playthrough slots (`pthru_0..5.ini`), Peak Hunter, and all 15 playthrough/endless modifiers (`Easy`, `Hard`, `Burst`, `Telekinesis`, `Little Buddy`, `Parry`, `Jumpy`, `Dizzy`, `Missiles`, `Sticky`, `God Mode`, plus Endless hazards).
- **Endless Shuffle**: `E_00`–`E_09` + W0–W4 pool, 61s timer, skips, modifier scaling, Demon meter, and Top 10 leaderboard.
- **Summer Villa & Minigames**: Costume House (25 costumes + paired ghost skins & jumpscare SFX), Sound Test (with pause & 0.75x mix toggle), Mystery Phone (20+ secret codes), Interactive Credits, and Bort Bash.
- **Old 3DS & New 3DS**: real-time fixed-timestep accumulator on Old 3DS, linear-heap guard for streaming audio, and multi-threaded audio/asset loading.

## How it works

- `tools/convert/` reads the original Godot 4 project (scenes, tile sets, textures, translations, demos) and writes the 3DS data into `build/romfs`: baked level images, collision shapes, sprites, music and sound effects.
- `source/` is the game, rewritten in C for the 3DS (citro2d, ndsp, Tremor). The golf rules, friction, bounces, scoring and ranks follow the original scripts.
- `pc/` replays the game's own attract-mode demos with the same C code, to check the physics against the original.

## Building (WSL / Linux)

Needs devkitARM with libctru, citro2d and libvorbisidec, Python 3 with Pillow and NumPy, plus makerom and bannertool for the CIA.

```
SOURCE=/path/to/uncanny-cat-golf-source ./build.sh convert
./build.sh 3ds          # UncannyCatGolf.3dsx
./build.sh 3ds cia      # UncannyCatGolf.cia (uses Banner1 by default, BANNER=2 or 3 to change)
./build.sh sim          # physics check against the attract demos
./build.sh modtest      # unit tests for all 15 modifiers, Endless Shuffle, Bort Bash & W3-W6 scenes
./build.sh gimtest 1    # tries shots at every World 1 gimmick
```

`./build.sh 3ds PROFILE=1` builds a copy that writes `sdmc:/ucg_prof.txt`: every frame whose work takes over 12 ms, split into parts, to find stutters. Music, sound decoding, the thoughts clips and save writes run on a second thread (`source/worker.c`); level loads happen while the screen is faded to black.

## Where the game's files live

The game reads its converted files from `sdmc:/3ds/Uncanny Cat Golf/` when that folder is there, and otherwise from inside the built-in RomFS (`.3dsx` and `.cia` release builds are self-contained).

```
LEAN=1 ./build.sh 3ds   # lean build: about 750 KB, only the port's own art inside (romfs/port/)
./build.sh sdcard       # the game's files as the "Uncanny Cat Golf" folder for the SD card's 3ds/ folder
```

The port's own art (the intro credits and NickBin's logo) is made by `tools/convert/credits.py` from `port-art/` and never uses the game's files; `port-art/README.md` lists where each picture comes from.

## When the game gets an update

See [UPDATING.md](UPDATING.md): `python tools/game_update.py diff <new source>` lists what changed and which port code each changed script maps to.

## Controls

- **Menus**: Full touch/stylus navigation across Main Menu, Playthroughs, Level Select, Settings, Summer Villa, Costumes, Sound Test, Mystery Phone, and Credits (D-pad / A / B also supported).
- **Gameplay**: Touch anywhere on the course, pull back, and let go to shoot.
- Pause: the II button or START. Restart: the Y button (top right) or Y. Skip a level: hold >> or X.
- L: switch between the zoomed course (fills the bottom screen, follows the cat) and the whole course.
