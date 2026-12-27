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
Homebrew Launcher). The older 3DS and 2DS models are not supported.

1. On a computer, open the **[converter](https://dentacool.github.io/rogue-legacy-3ds/)** and choose the folder where
   Rogue Legacy is installed. It takes a few seconds and happens inside your
   browser: your game files are not uploaded anywhere.
2. Save the zip and unpack it onto the root of the SD card. The port is in it.
   You should get `3ds/rogue-legacy/rogue-legacy.3dsx` and an `assets` folder beside it.
3. Put the game in the HOME menu: open **FBI**, choose *Remote Install → Scan QR
   Code* and scan the code below. Or install `3ds/rogue-legacy/rogue-legacy.cia`
   from the SD card with FBI. (Without it, **Rogue Legacy 3DS** also starts from the
   Homebrew Launcher.)

<p align="center">
  <img src="web/qr.png" width="180" alt="QR code of rogue-legacy.cia for FBI">
  &nbsp;&nbsp;
  <img src="docs/images/banner.png" width="300" alt="The banner in the HOME menu">
</p>

**To update**, copy the new `3ds` folder from [Releases](../../releases) over the
old one, and install the new `.cia` the same way as the first time. Your progress is in `3ds/rogue-legacy/save.txt`: keep it.

<p align="center"><img src="docs/images/converter.png" width="70%" alt="The converter page"></p>

## What it does

- The top screen shows the game, the bottom one the map, health, mana and gold,
  and the lists in the shops.
- Stereoscopic 3D with several depth modes (in the options); the slider sets the strength.
- Runs at 60 FPS in most rooms. The courtyard and the tower can drop to about 50 with 3D on.
- Eight languages: English, French, German, Spanish, Polish, Portuguese, Russian and Chinese.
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
| Start | Pause (then X: cheats, Select: options) |
| Touch screen | Zoom in and out |

## State of the port

The game can be played from the first heir to New Game+: the castle and its four
areas, enemies, bosses and rematches, the manor, equipment and runes, classes,
traits and special rooms.

Still missing or different: the pictures in the credits, the profile card in the
pause menu, the counters on the manor's skills, the quick drop option, the screen
that unlocks the last class, and a few menu and cutscene sounds.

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
- **[Project_CTR](https://github.com/3DSGuy/Project_CTR)**,
  **[bannertool](https://github.com/carstene1ns/3ds-bannertool)** and
  **[pycgfx](https://github.com/skyfloogle/pycgfx)**: the tools behind the `.cia` and its 3D banner.
- **[Azahar](https://azahar-emu.org/)**: the emulator used for testing.
- **[DentaCool](https://github.com/DentaCool)**: the New 3DS version, tested on a real
  console. Its code was written together with Claude (Anthropic).

## License

Rogue Legacy is the copyright of Cellar Door Games. This project is based on the
Rogue Legacy 1 source code and follows its **non-commercial** license: see
[LICENSE.md](LICENSE.md). It is not made or endorsed by Cellar Door Games or Nintendo.
