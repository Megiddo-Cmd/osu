# osu!lazer PSP Edition

A PSP-native C99 prototype targeting PSP-3000 (480×272, MIPS Allegrex). The port does not compile osu!'s C# runtime. The source under this worktree is currently a standalone native implementation; the official upstream fork is [Megiddo-Cmd/osu](https://github.com/Megiddo-Cmd/osu).

## Current implementation status

The source includes GU display setup with two VRAM color buffers and a depth buffer, a small 5×7 UI font, D-pad menu navigation, left analog pointer coordinates, R-trigger press/hold events, a bounded `.osu` standard-mode circle parser, and a streaming PCM-WAV audio output module with a sample-based clock.

The current screen is still a menu and input smoke test. Beatmap parsing and audio APIs are not yet connected to a playable chart/gameplay loop. The sample chart includes four circle objects. Slider/spinner, scoring, judgement windows, audio decoding, and gameplay pause/results are not implemented.

## Controls

- Main menu: D-pad or left analog stick moves the selection; Cross confirms; Circle returns; Start exits.
- Standard osu! input-test page: left analog stick moves the on-screen pointer over the full 480×272 range; R trigger emits `INPUT_CLICK` on press and remains set in `held` while held.
- Mode-input prototype page: Up/Down switches between Mania, Taiko, and Catch; Select cycles Mania 4B/5B/6B/8B while Left/Right remain lane controls. Mania follows DJMAX Portable-style lane ordering; Taiko maps D-pad Left/Circle to Don and L/R to Kai; Catch uses analog horizontal or D-pad Left/Right. These are input/layout demonstrations, not mode gameplay.

## Lightweight `.osu` parser

`src/beatmap.c` parses the current sample's v14-style sections into a caller-owned fixed-size `Beatmap` object. It reads standard mode (Mode 0), title, artist, audio filename, CircleSize, OverallDifficulty, the first valid timing-point beat length, and up to 2048 hit circles. Lines are bounded to 511 characters. Unsupported slider/spinner/object types are skipped and counted. Non-standard modes and object overflow are rejected. No previous parser existed in this port before this module; the parser follows the existing `assets/maps/Example.osu` layout rather than wrapping the original C# parser.

Run the host-side parser, controller, and mode-mapping tests with:

```sh
./tests/run-host-tests.sh
```

## Audio output and synchronization

`src/audio_sync.c` streams fixed 1024-frame blocks from a WAV file on a PSP audio thread. It currently accepts only little-endian RIFF PCM, 16-bit, stereo, 44.1 kHz audio. No complete song is bundled. The exposed clock estimates audible position from submitted frames minus frames remaining in the PSP audio channel, and clamps to the decoded data duration. MP3/OGG decode, resampling, pause/resume, audio/chart integration, and PSP/PPSSPP verification remain future work.

## Local PSPDEV setup

The toolchain is kept outside Git under `.tools/pspdev/` and ignored by `.gitignore`.

```sh
./tools/setup-pspdev.sh
make clean
make
```

The setup script downloads the official Ubuntu x86_64 release where applicable. On ARM64 it clones the official PSPDEV build bootstrap, runs its dependency installer, and builds into the local project prefix. That source-build route may install host packages and requires `sudo`; the PSPDEV build itself can take considerably longer than downloading a prebuilt archive. Set `PSPDEV=/absolute/path/to/pspdev` to use another local installation.

The PSPDEV compile and packaging step have completed; the generated artifact is `EBOOT.PBP`. PPSSPP and real PSP runtime testing have not been performed, so the executable is build-verified but not runtime-verified.

## Project layout

- `src/main.c`: menu, page state and application loop.
- `src/psp_ui.c`, `src/psp_ui.h`: GU renderer, 5×7 font, pointer indicator, and mode-input layouts.
- `src/psp_input.c`, `src/psp_input.h`: D-pad, analog pointer and R-click input.
- `src/mode_input.c`, `src/mode_input.h`: Mania, Taiko, and Catch button translation, tested by `tests/test_mode_input.c`.
- `src/beatmap.c`, `src/beatmap.h`: fixed-capacity standard-mode parser.
- `src/audio_sync.c`, `src/audio_sync.h`: WAV stream output and chart clock.
- `assets/maps/`: original chart fixture.
- `tests/`: host parser, input, and mode-mapping tests.
- `tools/setup-pspdev.sh`: ignored-local PSPDEV installation/bootstrap helper.

## Licensing and resources

The native PSP code in this worktree is independently written under the MIT License in `LICENSE`. The separate `ppy/osu` fork retains upstream repository licensing and history. Upstream game media/assets may have separate terms; this port currently includes no osu! upstream assets.
