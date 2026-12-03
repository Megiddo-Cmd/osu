# Validation & implementation notes

## Current validation record

| Check | Status | Evidence |
|---|---|---|
| Workspace/repository state | Passed | Existing project working tree used |
| Source structure | Implemented | UI, input, parser, and audio split into dedicated modules |
| Host parser/input tests | Passed | `./tests/run-host-tests.sh` checks four sample circles and mocked analog/R-click behavior |
| PSPDEV local setup | In progress | ARM64 host uses the official PSPDEV source bootstrap; no official Ubuntu ARM64 binary archive |
| PSP compilation / EBOOT | Not run | Requires PSPDEV bootstrap completion; not reported as complete |
| PPSSPP / PSP runtime test | Not run | No generated executable or emulator test |

## Implemented source behavior

- PSP GU initialization targets 480×272 with a 512-pixel framebuffer stride, two color buffers and a depth buffer in PSP VRAM.
- UI uses filled rectangle primitives and a small 5×7 ASCII bitmap font for readable labels.
- Controller sampling reports D-pad menu directions, full left-stick screen coordinates, and Cross/Circle/Start/R press edges; R held state is exposed for gameplay.
- Main menu opens labelled placeholder pages; Start exits, Circle backs out. Play is a display/input smoke-test page only.
- A bounded `.osu` parser reads standard-mode metadata, audio filename, timing-point beat length, and up to 2048 circle objects; unsupported object types are counted and skipped.
- An audio thread streams 16-bit stereo 44.1 kHz PCM WAV blocks and provides a sample-queue-derived playback clock; integration into gameplay remains pending.

## Known prototype limitations

- SDK API compatibility and VRAM buffer behavior still require compilation and PPSSPP testing.
- UI draws glyph pixels as individual GU rectangles; no atlas or batching optimization yet.
- Placeholder pages do not implement settings, song selection, or game logic.
- Audio output/parser modules are not connected to an actual chart-selection/gameplay flow; MP3/OGG decode and resampling are absent.
- Device memory/CPU use and input feel are unprofiled.
