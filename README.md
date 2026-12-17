# Final Fight ATX

Fight east along Austin’s Sixth Street, from Lamar Boulevard past the Driskill to I‑35. This experimental Neo Geo port maps the World arcade game’s 16 scenes and two bonus rounds onto one illustrated street. Play solo or bring a second player.

**This is a source release.** The playable build uses your own Final Fight World arcade set. You can build and test the separate scenery viewer without a game ROM, BIOS or Anniversary Edition checkout.

![Twelve Neo Geo scenery frames following Sixth Street from Lamar at sunset to I‑35 at night](docs/route.png)

## Choose a build

Run these commands from the project root. Each row adds to the tools in the previous one.

| Command | Result | Tools and inputs |
| --- | --- | --- |
| `make check` | Compile the street and run host checks | GNU Make, Python 3.9+, C11 and C++17 compilers, pkg-config, libpng |
| `make test` | Build and check the standalone scenery cartridge | [ngdevkit](https://github.com/dciabrin/ngdevkit) with its 68000 and Z80 toolchains |
| `make game-cart` | Build and check the two-player cartridge | Your `ffight.zip`, MAME with Lua, FFmpeg and ngdevkit’s `adpcmtool.py` |

On Debian or Ubuntu, `sudo apt install build-essential python3 pkg-config libpng-dev` covers the host checks. For cartridge builds, make sure `pkg-config --modversion ngdevkit` works and the cross compilers are on your path. The tested setup used ngdevkit 0.5 (package `0.5+202611251130-1`), m68k GCC 15.3.0 and MAME 0.289. The game checks the nullsound driver layout in [game/m1.py](game/m1.py). An offset mismatch means the installed driver differs from the tested version.

### Play the game

1. Put your World set at `roms/ffight.zip`. [The input reader](game/inputs.py) checks the required members and CRCs. The BIOS is only needed for emulation.
2. Put your Neo Geo BIOS at `roms/neogeo.zip`. Install [goneogeo](https://github.com/gregcmartin/goneogeo) as `goneo` on your path or build it in `../goneogeo`.
3. Run `make play` with zsh installed. On macOS, you can also double-click [Play.command](Play.command).

To keep the inputs elsewhere, set `ROM_DIR` to the folder containing `ffight.zip`, `GONEO_BIOS` to the BIOS ZIP and `GONEO` to the emulator executable. For example, if both archives are together, set `export ROM_DIR="$HOME/roms"` before running Make. Plain `make` builds the game when it finds the World set and the viewer otherwise.

Insert a credit and press **1**. Choose Guy, Cody or Haggar with the arrow keys and press **Z**. For co-op, insert two credits and press **2**.

| goneogeo controls | Player 1 | Player 2 |
| --- | --- | --- |
| Coin / start | 5 / 1 | 6 / 2 |
| Move | Arrow keys | I J K L |
| Attack or pick up | Z | Q |
| Jump | X | W |
| Special | Z + X | Q + W |

### Explore the street

Run `make play-scenery` with goneogeo and your BIOS. The silent viewer starts at Lamar. Pan with the left and right arrows, press **Z** for automatic travel, hold **X** to speed up, press **C** for the next block or **V** to return to Lamar. Hold up or down for the bonus views.

The [five source atlases](art/) and [tile compiler](tools/tiles.cpp) produce a 12,288-pixel street with animated reflections and traffic signals. It’s a stylized interpretation of Austin. The [route code](src/route.c) maps each scene to the street while preserving the game’s combat gates and stage transitions.

## Local outputs

| Target | Flash cartridge image | Emulator layout |
| --- | --- | --- |
| Game | `dist/Final-Fight-Sixth.neo` | `dist/tophuntr.zip` |
| Scenery | `dist/Austin-Sixth-Scenery.neo` | `dist/puzzledp.zip` |

The emulator ZIP names select compatible cartridge layouts. The emulator may display those games’ names and report checksum differences. Keep these builds separate from your game collection. Each launcher uses its own profile under `build/`. Keep all generated game files, captures and firmware local.

## What works and what differs

The [68000 adapter](game/build.py) runs the locally supplied World program, including its original fighting logic, animation scripts and enemy behavior. The [renderer](game/start.S) fits a 384-pixel playfield into 320 pixels. The HUD, static menu portraits, some cutscene text and wipes differ from the arcade display. The [sound driver](game/sound.s) plays 91 sampled cues with 19 shortened music loops.

The game supports two players. The three-player Anniversary Edition routines are optional tests for the scenery viewer. Verification covers emulator play, individual scenes, accelerated transitions and selected combat replays. A continuous unassisted playthrough and physical MVS, AES and flash cartridge tests remain open.

## Development and license

See [Contributing](CONTRIBUTING.md) for emulator tests and source packaging, [Credits and dependencies](THIRD_PARTY.md) for provenance, and [Security](SECURITY.md) for reporting guidance.

Project contributions are offered under [GNU GPL v3](LICENSE) (GPL-3.0-only). This license excludes third-party game data, firmware and trademarks. Final Fight ATX is an independent fan project unaffiliated with Capcom or SNK.
