# Rogue Legacy for New Nintendo 3DS

An unofficial, native port of **Rogue Legacy** (Cellar Door Games, 2013) to the
New Nintendo 3DS, with stereoscopic 3D and both screens in use. It is written in
C++ from the official [Rogue Legacy 1 source code](https://github.com/flibitijibibo/RogueLegacy1).

[Українською](README.uk.md) · **[Get the game files ready](https://dentacool.github.io/rogue-legacy-3ds/)** · [Releases](../../releases)

<p align="center">
  <img src="docs/images/courtyard.png" width="24%" alt="The courtyard before the castle">
  <img src="docs/images/castle.png" width="24%" alt="Castle Hamson">
  <img src="docs/images/forest.png" width="24%" alt="Forest Abkhazia">
  <img src="docs/images/tower.png" width="24%" alt="The Maya">
</p>
<p align="center">
  <img src="docs/images/dungeon.png" width="24%" alt="The Land of Darkness">
  <img src="docs/images/boss.png" width="24%" alt="A boss fight">
  <img src="docs/images/shop.png" width="24%" alt="The blacksmith's shop">
  <img src="docs/images/heirs.png" width="24%" alt="Choosing an heir">
</p>

> **You need your own copy of the game**, for example from Steam. The port comes
> without the game's pictures, sounds and music.

## Install

You need a **New** 3DS or **New** 2DS that runs homebrew (Luma3DS and the
Homebrew Launcher). There is a separate, experimental
file for the older 3DS and 2DS models: see [below](#old-3ds-and-2ds-experimental).

### 1. The game files (always needed)

> **Steam on Windows:** first switch the game to its `fna-win32` version. In Steam, right-click
> Rogue Legacy, then Properties → Game Versions & Betas → `fna-win32`, and wait for the download.
> The usual Windows version lacks some of the files. You can switch back after converting.

1. On a computer, open the **[converter](https://dentacool.github.io/rogue-legacy-3ds/)** and choose the folder where
   Rogue Legacy is installed. It takes a few seconds and happens inside your
   browser: your game files are not uploaded anywhere.
2. Save the zip and unpack it onto the root of the SD card. You should get the
   folder `3ds/rogue-legacy` with `assets`, `rogue-legacy.cia` and `rogue-legacy.3dsx` in it.

### 2. The icon in the HOME menu: choose one

| | **A. With the game's own logo** | **B. By QR code** |
|---|---|---|
| Banner | the original logo, taken from your copy | a logo drawn for this port |
| How | in **FBI**: *SD → 3ds → rogue-legacy → rogue-legacy.cia → Install CIA* | in **FBI**: *Remote Install → Scan QR Code*, and scan the code below |
| Internet on the console | not needed | needed |

It is the same game either way, with the same save. Installing one replaces the
other. The file from the zip holds a picture of the game, so please do not share it.

<p align="center">
  <img src="web/qr.png" width="180" alt="QR code of rogue-legacy.cia for FBI">
  &nbsp;&nbsp;
  <img src="docs/images/banner.png" width="300" alt="The banner of the QR version in the HOME menu">
</p>

On a New 3DS you can also skip this step and start **Rogue Legacy 3DS** from the Homebrew
Launcher. If it says that there is not enough memory, install the `.cia` instead.

**To update**, install the new version the way you chose: by the QR code, or with a
new zip from the converter. For the Homebrew Launcher, copy the `3ds` folder of the
[release](../../releases) over the old one. Your progress is in
`3ds/rogue-legacy/save.txt`: keep it.

<p align="center"><img src="docs/images/converter.png" width="70%" alt="The converter page"></p>

### Old 3DS and 2DS (experimental)

The game files are the same, but install `rogue-legacy-old3ds.cia` instead of
`rogue-legacy.cia`: it is in the zip, and in the [releases](../../releases). The Homebrew
Launcher version does not run there. So far it has only been tried on a New 3DS limited to
an old one's speed and memory: about 25 to 30 frames per second, simpler colours and longer
loading. If you try it on a real old 3DS, please say how it went in an [issue](../../issues).

## What it does

- The top screen shows the game, the bottom one the map, health, mana and gold,
  and the lists in the shops.
- Stereoscopic 3D with several depth modes (in the options); the slider sets the strength.
- Runs at 60 FPS in most rooms. The courtyard and the tower can drop to about 50 with 3D on.
- Nine languages: the eight of the original (English, French, German, Spanish, Polish,
  Portuguese, Russian and Chinese) and **Ukrainian**, made for this port: texts, fonts and titles.
- A cheat menu and an FPS counter, for those who want them.

## Controls

| Button | Action |
|---|---|
| Circle Pad / D-Pad | Move, Up to talk and open |
| B | Jump (Down + B: drop through a platform) |
| Y | Attack |
| A | Spell |
| L | Class power |
| ZL / ZR | Dash left / right, with the rune |
| Select | Map |
| Start | Pause (then X: cheats, Y: hero card, Select: options) |
| Touch screen | Zoom in and out |

## State of the port

The game can be played from the first heir to New Game+: the castle and its four
areas, enemies, bosses and rematches, the manor, equipment and runes, classes,
traits and special rooms.

Still missing or different: the flashback after the last diary entry, the gate
of the loading screen, the studio's splash screen and the menu that remaps the keys.

**Something broke?** Open an [issue](../../issues) and attach
`3ds/rogue-legacy/log.txt`; it often says why. Never attach the `assets` folder.

## Build it yourself

With Docker and git:

```sh
sh tools/build_3ds.sh        # build/3ds/rogue-legacy.3dsx and .cia
```

The game files can also be made without the browser, with Python 3, a C++17
compiler and git:

```sh
sh tools/make_assets.sh "<your game>/Content"
sh tools/copy_assets_3ds.sh "<SD card>"
```

The code also builds for the Miyoo Mini Plus and for computers with SDL2: see
[docs/MIYOO.md](docs/MIYOO.md). Notes for developers are in [AGENTS.md](AGENTS.md).

## Credits

- **[Cellar Door Games](https://www.cellardoorgames.com/)**: Rogue Legacy, and the
  release of its source code. If you like the game, buy it.
- **[Ethan Lee (flibitijibibo)](https://github.com/flibitijibibo/RogueLegacy1)**: the
  published source code and the FNA version of the game.
- **[misotrap](https://github.com/misotrap/rogue-legacy-c)**: Rogue Legacy C, the C++
  port for the Miyoo Mini Plus that this one is built on.
- **[devkitPro](https://devkitpro.org/)**: devkitARM, libctru and citro3d.
- **[Project_CTR](https://github.com/3DSGuy/Project_CTR)** and
  **[bannertool](https://github.com/carstene1ns/3ds-bannertool)**: the tools behind the `.cia` and its banner.
- **Junicode** (Peter S. Baker), **EB Garamond** (Georg Duffner, Octavio Pardo) and
  **Yeseva One** (Jovanny Lemonad): the Ukrainian letters and titles, under the
  [SIL Open Font License](port/assets/fonts/OFL.txt).
- **[Azahar](https://azahar-emu.org/)**: the emulator used for testing.
- **[DentaCool](https://github.com/DentaCool)**: the New 3DS version, tested on a real
  console. Its code was written together with Claude (Anthropic).

## License

Rogue Legacy is the copyright of Cellar Door Games. This project is based on the
Rogue Legacy 1 source code and follows its **non-commercial** license: see
[LICENSE.md](LICENSE.md). It is not made or endorsed by Cellar Door Games or Nintendo.
