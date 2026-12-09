# Uncanny Cat Golf 3DS

A native C Nintendo 3DS port of [Uncanny Cat Golf](https://slappyhappy2000.itch.io/uncanny-cat-golf) by SH2K (SlappyHappy2000), Haze Weathers, mbx8rt, Penny Rigate, greenhead352, bibizu, and the Canny Crew.

Built directly on `citro2d`, `ndsp`, and Tremor (`libvorbisidec`), the port splits the game across both screens: you aim and shoot on the bottom touch screen by dragging back with the stylus, while the top screen displays strokes, level bonus, timer, rank targets, and the Cat Thought Displayer 9000. All menus, settings, and extras support full touch navigation alongside D-pad and face-button controls. Self-contained `.3dsx` (Homebrew Launcher) and `.cia` (HOME Menu) releases run on both New 3DS / New 2DS XL and Old 3DS / 2DS consoles.

## What's Included

- **Main Campaign (113 Levels, Worlds 0–6)**: Full progression across Worlds 0–6 including multi-gimmick and set-piece stages—slot machines (`2-17`), lights-out (`3-10`), Four Leaf Marathon (`3-11`), The Chuckle Coaster (`3-18`), swimming courses (`P-01`–`P-18` / `P-15`), portals, nukes, prism gates, Horse boss battles, metronome tile layers, wizard spells (`5-16`), and the Golden Tee ending (`5-18`).
- **Playthroughs & 15 Modifiers**: Six independent playthrough save slots (`pthru_0..5.ini`), Peak Hunter mode, and all 15 playthrough and Endless modifiers (`Easy`, `Hard`, `Burst`, `Telekinesis`, `Little Buddy`, `Parry`, `Jumpy`, `Dizzy`, `Missiles`, `Sticky`, `God Mode`, plus Endless hazards).
- **Endless Shuffle**: Randomized runs drawing from `E_00`–`E_09` and Worlds 0–4 with a 61-second timer, skips, modifier scaling, Demon meter, and a local Top 10 leaderboard.
- **Summer Villa & Bort Bash**: Costume House (25 playable costumes paired with ghost skins and jumpscare audio), Sound Test (with pause and 0.75x pitch toggle), Mystery Phone secret numbers, Interactive Credits, and the Bort Bash minigame.
- **Title Screen & Attract Mode**: Animated title backdrop, splash lines, and attract-mode replays.
- **Old 3DS & New 3DS Support**: Background worker thread (`source/worker.c`) for music, SFX preloading, Thoughts frames, and saves during screen fades, a fixed-timestep accumulator on Old 3DS, and linear-heap guards for streaming Ogg Vorbis audio.

## Controls

- **Menus**: Touch/stylus navigation across Main Menu, Playthroughs, Level Select, Settings, Summer Villa, Costumes, Sound Test, Mystery Phone, and Credits (D-pad / A / B also supported).
- **Shooting**: Touch anywhere on the bottom screen, pull back to aim, and release to launch.
- **Course Shortcuts**: `L` (or bottom-left zoom button) toggles zoomed vs. full-course view; `START` (or `II`) pauses; `Y` restarts; hold `X` (or `>>`) to skip.

## How It Works

- `tools/convert/` parses the original Godot 4 project (`.tscn`, `.tres`, textures, localization CSVs, attract `.tres` demos) and outputs 3DS-ready RomFS data into `build/romfs` (LZ11-compressed `.t3x` sheets, baked lighting maps, merged tile collision polygons, and Ogg Vorbis music/SFX).
- `source/` reimplements the physics, golf rules, gimmicks, modifiers, Endless Shuffle, Summer Villa, and dual-screen rendering in C.
- `pc/` compiles the shared physics and gameplay C modules natively on PC (`ucgsim`, `modtest`, `gimtest`) to verify demo parity, modifiers, and gimmick behavior across all worlds.

## Building from Source (WSL / Linux)

Requires devkitARM (`libctru`, `citro2d`, `libvorbisidec`), Python 3 with Pillow and NumPy, and `makerom` + `bannertool` for `.cia` builds:

```bash
SOURCE=/path/to/uncanny-cat-golf-source ./build.sh convert
./build.sh 3ds          # UncannyCatGolf.3dsx
./build.sh 3ds cia      # UncannyCatGolf.cia (Banner1 by default; set BANNER=2 or 3)
./build.sh sim          # physics parity check against attract-mode demos
./build.sh modtest      # unit tests for modifiers, Endless Shuffle, Bort Bash, and set-piece scenes
./build.sh gimtest 1    # gimmick checks for World 1 (0–6 supported)
```

Passing `PROFILE=1` to `./build.sh 3ds` enables frame-time logging to `sdmc:/ucg_prof.txt` for frames over 12 ms.

## Updating for Newer Game Versions

See [UPDATING.md](UPDATING.md). Running `python tools/game_update.py diff <new source>` compares a newer Godot source drop against [tools/ported-source.txt](tools/ported-source.txt) and lists which C modules correspond to changed GDScript files.
