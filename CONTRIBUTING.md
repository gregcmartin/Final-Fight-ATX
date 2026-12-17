# Contributing

Start with `make check`. It compiles the host tools, validates the 16 sections and two bonus views, and checks tile ranges, signals, relocation offsets and missing-input handling. See the [build guide](README.md#choose-a-build) for dependencies. The [CI workflow](.github/workflows/source.yml) uses [actions/checkout](https://github.com/actions/checkout/releases/tag/v7.0.1) and runs the host checks, packaging checks and shell lint without private inputs.

## Test a change

For the Go integration tests, set `GONEO_DIR` to a goneogeo source checkout or place it at `../goneogeo`. The tests use Go’s build overlay to load test code. The reference checkout was `2d424045568257d8b24ded57045601c7dc7de0d7`. Use Go 1.25 or newer and provide the relevant regional BIOS files in your local `neogeo.zip`.

| Command | Coverage |
| --- | --- |
| `make test` | Build the viewer and compare both cartridge formats |
| `make verify` | Drive the viewer in goneogeo and check all 11,969 camera positions |
| `make verify-regions` | Repeat the viewer run with US, Japanese and European MVS firmware |
| `make verify-mame` | Drive the viewer to I‑35 in MAME |
| `make game-verify` | Test fighters, co-op, regional boots, scenes, continues and combat on the playable build |

To exercise the optional Anniversary Edition routines, run `make verify AE_DIR=/path/to/FinalFightAE-Source` with the [upstream checkout](THIRD_PARTY.md#project-lineage). Leave `AE_DIR` unset to return to the standalone viewer.

The game suite starts 18 scenes separately. Its route test accelerates exits and moves the camera to the final endpoint. [The paired replay](game/compare.lua) compares selected motion, health, animation and scroll fields over 1,050 frames per fighter in MAME. Differences can appear later in an encounter. Include the fighter, scene and first affected frame in a report.

For local inspection, `make capture` produces a scenery tour and `make game-capture` records a game replay. Use `./game/contact.sh` after game verification to assemble a contact sheet. Keep all game captures local.

## Prepare a source package

Review the changes and stage only the source, tests, docs and project artwork intended for release. Never add game data, disassemblies, BIOS files, cartridges, saves, logs, credentials or local paths. When updating approved artwork, inspect the images and metadata, then regenerate `art/SHA256SUMS` with `shasum -a 256 art/*.png docs/route.png > art/SHA256SUMS`.

From a Git checkout, run the following after staging.

```sh
git diff --cached --check
git ls-files --stage
make check
python3 tools/release.py --check
make source
(cd release && shasum -a 256 -c SHA256SUMS)
unzip -l release/finalfightatx-source.zip
```

The packager reads the Git index. It skips unstaged edits and rejects unrecognized paths, symlinks, submodules, binary text files and mismatched artwork. Update [the allowlist](tools/release.py) deliberately when adding a new file category. Review the entire tree and scan an extracted copy for secrets before distribution. The path checks cannot establish ownership or detect every secret.

Use the source ZIP and checksum under `release/` for distribution. Files under `dist/` are local cartridge builds. Packaging does not commit, tag, upload or publish anything.
