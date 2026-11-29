# Contenu Renegade

A monophonic synthesizer plugin (VST3, AU, standalone) after the Moog Rogue (model 342A) of 1981, modelled from its
service schematic. Website: https://rvanraamsdonk.github.io/vst3-contenu-renegade/ · Downloads: [Releases](../../releases).

The panel is the instrument's: two oscillators with sync, a three-input mixer that overdrives, a four-pole
transistor ladder filter, one contour generator with three VCA modes, and a modulation oscillator with sample
and hold. Presets, velocity, bend range and drift are added in a Settings sheet so the panel stays the
instrument's. The owner's manual is [docs/Renegade-Manual.pdf](docs/Renegade-Manual.pdf).

## Repository

| Path | What |
|---|---|
| `dsp/` | The engine in plain C++, no dependencies: `RogueEngine.h` (the circuit), `Presets.h` (32 factory presets) |
| `plugin/` | JUCE processor and editor |
| `contenu/` | The shared Contenu design kit (`DESIGN.md`, `ui/`); same kit in Protean, Siel and Origin |
| `tests/` | Engine tests against the service manual's figures |
| `tools/` | `render` (demo WAVs), `ui_snapshot` (editor to PNG without a host) |
| `docs/` | [circuit-notes.md](docs/circuit-notes.md) (schematic to model), [design.md](docs/design.md) (UI), `manual/` (manual source and build), `reference/` (the Rogue service manual and schematic), `index.html` (website) |
| `third_party/fonts/` | Inter, JetBrains Mono, Michroma (SIL OFL) |

## Build

Release builds for Windows and macOS come from `.github/workflows/build.yml` (run by hand or on a `v*` tag). JUCE 8.0.8 is downloaded on the first configure (or `-DRENEGADE_JUCE_PATH=<checkout>`).

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release
```

`-DRENEGADE_BUILD_PLUGIN=OFF` builds only the engine tests and `render`; `-DRENEGADE_BUILD_SNAPSHOT=ON` adds `ui_snapshot`.

**Windows:** `.\build.cmd -Setup` once (admin: makes `C:\Program Files\Common Files\VST3\Renegade\` writable),
then `.\build.cmd` pulls `main`, builds, tests and installs the VST3 and the manual. `.\build.cmd -Auto` checks `main`
every 5 minutes and builds when Cubase is closed (`-AutoOff` stops it; log in `build\auto-build.log`).

**macOS:** Xcode and `brew install cmake ninja`, then `./build.sh` (installs VST3 and AU to `~/Library/Audio/Plug-Ins`,
the manual to `~/Library/Contenu/Renegade`).

**Manual:** `docs/manual/build.py --snapshot <path to ui_snapshot>` renders the screenshots and writes
`docs/Renegade-Manual.pdf` (needs Pillow, Node with Playwright, pdftotext, xvfb-run on Linux). Rebuild it after UI changes.

## Licence

GPL-3.0 (see `LICENSE`). Fonts: SIL Open Font License (`third_party/`). JUCE is fetched at build time under its own licence.
Moog and Rogue are trademarks of Moog Music Inc. Renegade is an independent product by Contenu, not affiliated with
or endorsed by Moog Music.
