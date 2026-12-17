# Credits and dependencies

## Project lineage

This project grew out of work in [Final Fight Anniversary Edition](https://github.com/originalgrego/FinalFightAE-Source/tree/5250b09d128997a43e4a4fef6c683577a37bdd0e) by **Grego and Rotwang**. Their project credits both authors and specifies GNU GPL v3. The port retains that [license](LICENSE) for project contributions.

[game/word-sites.txt](game/word-sites.txt) records 156 instruction offsets identified from the upstream World listing. [game/ptr.py](game/ptr.py) reads the instructions from a locally supplied archive. The upstream listing, ROMs, palette binaries and full Anniversary Edition tree are omitted. The optional [AE translator](tools/ae68k.py) reads selected camera and gameplay routines from a separate checkout only when `AE_DIR` is set.

## Austin artwork

The five PNG atlases were created for this project with OpenAI image generation. [The prompts](art/prompts.txt) describe the storefronts, lighting and route. The [compiler](tools/tiles.cpp) lays out the street, signs, road and animation tiles. [The preview](docs/route.png) shows the scenery viewer. You can rebuild the artwork from the committed atlases without an image service.

## External inputs

Final Fight and its game content belong to Capcom. Neo Geo and its firmware belong to SNK and the relevant rights holders. Other names and marks belong to their respective owners. No endorsement is implied.

The project license covers the port’s contributions. It grants no rights to arcade programs, graphics, music, samples, BIOS files or third-party marks. Game builds incorporate material from the local inputs. Keep those builds and their extracted data out of source releases.

## External tools

- [ngdevkit](https://github.com/dciabrin/ngdevkit) provides the cross-development environment, runtime and nullsound driver. See its [library license](https://github.com/dciabrin/ngdevkit/blob/master/COPYING.LESSER). The game adapts the installed linker script and sound driver locally.
- [libpng](https://libpng.org/pub/png/libpng.html) reads the source atlases. [MAME](https://www.mamedev.org/) with Lua drives local menu and sound capture and independent emulator checks. [FFmpeg](https://ffmpeg.org/) processes audio and optional videos.
- [goneogeo](https://github.com/gregcmartin/goneogeo) runs the cartridges and hosts the Go integration tests.

Install these tools separately. Their own licenses apply.
