# Validation & implementation notes

## Current validation record

| Check | Status | Evidence |
|---|---|---|
| Workspace/repository state | Passed | Existing project working tree used |
| Source structure | Implemented | UI, raw input, mode mapping, parser, and audio split into dedicated modules |
| Host parser/input/mode tests | Passed | `./tests/run-host-tests.sh`: four sample circles, mocked analog/R-click, Mania 4B/5B/6B/8B, Taiko Don/Kai, and Catch direction |
| PSPDEV local setup | Passed | Official PSPDEV source build completed on ARM64; `psp-config`, PSPSDK headers, and `lib/build.mak` are present under `.tools/pspdev` |
| PSP compilation / EBOOT | Passed | `make clean && make` completed; `EBOOT.PBP` and MIPS Allegrex `osu-psp.elf` generated |
| PPSSPP / PSP runtime test | Not run | PPSSPP is not installed in this environment; no emulator or real-device run was performed |

## Implemented source behavior

- PSP GU initialization targets 480×272 with a 512-pixel framebuffer stride, two color buffers and a depth buffer in PSP VRAM.
- UI uses filled rectangle primitives and a small 5×7 ASCII bitmap font for readable labels.
- Controller sampling reports D-pad directions, full left-stick screen coordinates, and Cross/Circle/Start/Select/L/R/Square/Triangle press edges; R held state remains available for standard osu! input.
- `src/mode_input.c` translates Mania 4B/5B/6B/8B DJMAX-style lanes, PSP Taiko D-pad Left/Circle Don and L/R Kai, and Catch horizontal analog/D-pad movement. The mode-input page uses Up/Down for mode selection and Select for Mania key count, and visualizes controls only; no mode gameplay or scoring is implemented.
- Main menu opens labelled placeholder pages; Start exits from the menu and returns from the mode-input page. Play is a display/input smoke-test page only.
- A bounded `.osu` parser reads standard-mode metadata, audio filename, timing-point beat length, and up to 2048 circle objects; unsupported object types are counted and skipped.
- An audio thread streams 16-bit stereo 44.1 kHz PCM WAV blocks and provides a sample-queue-derived playback clock; integration into gameplay remains pending.

## Known prototype limitations

- SDK compile compatibility passed; GU buffer behavior and controller feel still require PPSSPP or real-device testing.
- UI draws glyph pixels as individual GU rectangles; no atlas or batching optimization yet.
- Placeholder pages do not implement settings, song selection, or game logic. The `.osu` parser remains standard-mode circles only and rejects non-standard modes; Mania/Taiko/Catch beatmap objects are not parsed.
- Audio output/parser modules are not connected to an actual chart-selection/gameplay flow; MP3/OGG decode and resampling are absent.
- Device memory/CPU use and input feel are unprofiled.
