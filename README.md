# Mugen-NX2

**English** | [Português](README.pt-BR.md)

A MUGEN-compatible engine written in C++ for Nintendo Switch 2 (homebrew). Author: MEGASLAVMAN.

**This repository contains code only.** Characters, stages, sounds, music and artwork are not included.

The in-game text is in Portuguese.

## What's new (1.25 to 1.28)

- **Combo counter (1.28):** adds each HitDef's `numhits`.
- **Custom states (1.28):** state -3 no longer runs while a character uses another player's states (as in MUGEN), and a normal hit returns the target to its own states.
- **Faster VS screen (1.27):** only what is needed at the start is preloaded; each later round's announcement loads when that round starts.
- **Character fixes (1.26):** effects are no longer drawn far from the character; a HitDef with `numhits = 0` now hits; when a state is defined twice the first one is used; the attacker's negative states no longer run on the opponent.
- **Widescreen (1.25):** scrolling backgrounds of specials now cover the whole screen.

Full history: [CHANGELOG.md](CHANGELOG.md).

## Modes

| Mode | How it works |
|---|---|
| Arcade | 7 opponents in a row |
| Survival | One round per opponent; your remaining life carries over, plus 30% recovery |
| Versus | Player vs player, or player vs CPU |
| Watch | CPU vs CPU |
| Team (Turns) | In Arcade, Versus and Watch: each side picks 2 to 4 fighters who fight one at a time; the survivor keeps the remaining life |
| Training | Idle dummy, life and power bar refill |
| Options | Difficulty, time, life, rounds and volume (saved to `options.cfg`) |

## Requirements

- A Switch 2 that already runs homebrew (hbmenu).
- Your own characters, stages and `data/` files (from a MUGEN/Ikemen pack you have).

## Installation

1. Download `Mugen-NX2.nro` from [Releases](https://github.com/MEGASLAVMAN/Mugen-NX2/releases/latest) (or build it, see **Building**).
2. Copy it to `/switch/Mugen-NX2/` on the SD card.
3. Put the `chars/`, `stages/`, `sound/` and `data/` folders next to it.
4. Open **Mugen-NX2** from hbmenu.

If you copy files over FTP, close the FTP server before launching the game.

## Controls

### Menus

| Button | Action |
|---|---|
| D-pad or left stick | Move |
| A | Confirm |
| B | Back |
| L / R | Change character color |
| + | Versus with 2 controllers: switch the opponent between CPU and player 2 |

### Fight

| Switch 2 | MUGEN button |
|---|---|
| D-pad or left stick | Walk, jump, crouch |
| B | a |
| A | b |
| L | c |
| Y | x |
| X | y |
| R | z |
| ZR | x + y together (special) |
| ZL | a + b together (special) |
| - | start (in-fight) |
| + | Pause |
| Any attack button or − during the intro | Skip the character intros |

Characters whose normal attacks use only a, b, c (most of the tested pack) get Y = a and X = b, with their specials on ZR/ZL. Otherwise attacks are on Y, X (x, y) and B, A (a, b), with z on R and c on L; ZR and ZL trigger the two-button specials. In Eugeo's intro, ◀ ▶ change the color and − confirms. Megumin has no normal attacks: hold − to charge power and use ↓ + B, A or L; with enough power, Y casts Explosion.

Special moves follow each character's `.cmd` file. Hold back to guard. The left stick reads eight equal directions, which makes quarter-circle motions easier.

The pause menu has Continue, Command list (built from the character's `.cmd`, shown with Switch buttons), Character change, Main menu and Exit.

Music: each stage plays its own track; the menu uses `data/menu.mp3`, the select screens `data/select.mp3` and the victory screen `data/win.mp3`.

## How it works

**1. Startup.** The game reads the `chars/` and `stages/` folders, takes each character's name from its `.def` and its portrait from the sprite file, and loads your saved options. That is why new content shows up without editing any list.

**2. Loading a fight.** It reads the files each character's `.def` points to:

| File | What it holds |
|---|---|
| `.def` | Name and list of the other files |
| `.sff` | Sprites and palettes |
| `.air` | Animations and hitboxes |
| `.cmd` | Button commands for moves |
| `.cns` / `.st` | States: how each move behaves |
| `.snd` | Sounds and voices |

The stage `.def` sets the background layers and the music.

**3. The fight.** Runs one game tick per screen refresh. A short intro (at most about 5 seconds) is followed by control of the fighters. The CPU opponent follows the difficulty set in Options.

**4. Picture and sound.** Drawing uses OpenGL ES 3. Sound effects and MP3/OGG music are mixed on a separate thread.

**The code** (`source/`): `data.hpp` reads the files, `expr.hpp` evaluates MUGEN triggers, `fight.hpp` runs the states, `game.hpp` handles rounds and the camera, `ui.hpp` the menus, `gfx_*.hpp` the drawing, `sff.hpp` the sprites, `snd.hpp` the audio and `main.cpp` the Switch side.

## SD card layout

```
/switch/Mugen-NX2/
  Mugen-NX2.nro
  chars/      one folder per character
  stages/     stage .def and .sff files
  sound/      stage music (.mp3 or .ogg)
  data/       Lifebar/ (lifebar used by system.def), fight.def, fight.snd, common.snd, fightfx.sff, fightfx.air, menu.mp3, menu.sff (optional)
```

## Adding characters

1. Copy the character's folder into `chars/`, for example `chars/Someone/`.
2. Ideally the main file has the same name as the folder (`Someone/Someone.def`). Otherwise the game uses the first `.def` it finds.
3. Open the game. There is no need to edit `select.def`.

## Adding stages

Copy the stage's `.def` and `.sff` into `stages/`, keeping the paths the `.def` uses. It shows up in the stage list.

## Adding music

**Stage music**

1. Copy the `.mp3` into `sound/`, for example `sound/my-song.mp3`.
2. Open the stage's `.def` in a text editor and set:

```
[Music]
bgmusic = sound/my-song.mp3
```

The path is relative to `/switch/Mugen-NX2/`.

**Menu music:** replace `data/menu.mp3`, keeping the same name.

**Lifebar, announcer and sounds:** the lifebar is read from the pack (`data/Lifebar/fight.def`, or `data/fight.def`): life and damage bars, power gauge, portraits, names, timer, combo counter, win icons, round/KO animations, intro timings and announcer voice. Hit sounds come from its `common.snd` and voices from each character's own `.snd`, as in MUGEN.

MP3 or OGG Vorbis. Tracks loop automatically. The menu tracks can also be `.ogg`.

## Editing like MUGEN

- `data/select.def`: order of characters and stages, each character's stage (used in Arcade) and `music=`. Folders not listed are added at the end.
- `data/system.def`: the versus screen shown while the match loads (`[VS Screen]`, `[VersusBG]`, `vs.bgm`). A button skips it. It needs `system.def` and `system.sff` in `data/`.
- After the match it goes straight on, as MUGEN does. `[Victory Screen]` is shown only with `enabled = 1`.
- The character and stage select screen follows `[Select Info]` and `[SelectBG]`: grid, cursors, big portraits, names and stage line.

## Limitations

This is a custom engine and still incomplete. What is missing:

**Files**
- Sprites in **SFF v1** (WinMUGEN) or **SFF v2** (MUGEN 1.0/1.1), from version 1.9. Old characters may also need MUGEN's `common1.cns` in their own folder or in `data/` (not included).
- Music in MP3 or OGG Vorbis only.
- Ikemen GO scripts (ZSS and Lua) are not read.

**Effects and moves**
- `ForceFeedback` (vibration) is new and still needs testing on the console.
- `ReversalDef`, `Zoom`, `Offset`, `GameMakeAnim` and `MakeDust` are new and have not been compared with real MUGEN yet.
- Some effects may look different from the original MUGEN.
- Guard and stun gauges of the lifebar are not drawn.
- Widescreen: fighters move within the central 4:3 area, and large 4:3 special backgrounds are stretched to the edges.

**Modes and content**
- Team fights only in Turns mode: no Simul or co-op yet.
- No online play.
- Storyboards play in Arcade (character intro/ending, game over), but no character in the Isekai Battle pack ships its own. Music in MP3 or OGG only.

## Troubleshooting

- **A character is missing:** check that its folder has a `.def` and a valid `.sff`. `log.txt`, in the game folder, lists skipped characters.
- **An old character does not react to hits or stays still:** add MUGEN's `common1.cns` to the `data/` folder.
- **A stage does not load:** the `.sff` must be v2 and located where the `.def` points.
- **No music:** the file must be `.mp3` or `.ogg`.

## Building

You need devkitPro and libounce. Then run `./build.sh`.

`mkmenu.py` generates `data/menu.sff` from the screens of a screenpack you already have.

## Third party

- `source/minimp3.h`: [minimp3](https://github.com/lieff/minimp3), CC0.
- `source/stb_vorbis.inc`: [stb_vorbis](https://github.com/nothings/stb), public domain / MIT.
- `source/font_data.hpp`: atlas generated from the DejaVu Sans Bold font.
