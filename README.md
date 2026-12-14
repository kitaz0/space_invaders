# Space Invaders

A Space Invaders arcade emulator with Windows and RP2350B frontends, sharing
an Intel 8080 CPU implementation and arcade I/O code.

The Windows frontend uses DirectX 11 and ImGui. The embedded frontend runs on a
custom board with HDMI output and three buttons. The emulator supports the
instructions needed by the game.

## Hardware

The board has an RP2350B, 16 MiB SPI flash, 8 MiB PSRAM, HDMI, USB-C, and a
microSD slot. Space Invaders runs from internal RAM and doesn't use the PSRAM or
SD card. HSTX video uses GPIO 12-19. The three buttons use GPIO 31, 32, and 39
with pull-ups. The embedded build targets this board's wiring and needs
adaptation for other RP2350 boards.

## Dependencies

- CMake 3.24+ and a C++20 compiler.
- Windows: Visual Studio 2022 or newer with the C++ desktop tools and Windows SDK.
- Embedded: Pico SDK 2.3.1, Ninja, and Arm GCC (tested with 15_2_Rel1).
- [Dear ImGui](external/imgui/), [stb_image](external/stb_image/), and the
  [DDS texture loader](external/DDSTextureLoader/) are bundled in `external/`.

The Space Invaders ROM isn't included. Concatenate `invaders.h`, `invaders.g`,
`invaders.f`, and `invaders.e` in that order into
`src/win_frontend/rom/invaders.rom` before building.

## Windows

```powershell
cmake -S . -B build/desktop -A x64
cmake --build build/desktop --config Release
cd build/desktop/Release
./win_frontend.exe
```

Run from the executable's directory. The ROM and shaders are loaded from there.

| Key | Action |
| --- | --- |
| A / D | Move left / right (both players) |
| Space | Fire (both players) |
| Enter | Insert coin |
| 1 / 2 | Start one-player / two-player game |

ImGui provides pause/step controls, a memory viewer, disassembly, runtime
statistics, and a game-speed toggle.

## RP2350

Install the SDK and toolchain through the Raspberry Pi Pico VS Code extension.
The build preset uses the extension's Windows installation under `.pico-sdk`.
Run these commands with the Pico tools on PATH:

```sh
cmake --preset pico
cmake --build --preset pico
```

Hold BOOTSEL while connecting USB, then copy
`build/pico/space_invaders_pico.uf2` to the board's USB drive.

For subsequent uploads, open this folder in VS Code and select
**Terminal > Run Task > Run Pico**. This builds and flashes the firmware.

| Button | Action |
| --- | --- |
| Left (GPIO 31) | Move left |
| Middle (GPIO 32) | Fire |
| Right (GPIO 39) | Move right |
| Both outer buttons, then release | Insert coin |
| All three buttons, then release | Start one-player game |

Frame timings and memory usage are printed over USB serial.

Video output is adapted from Raspberry Pi's BSD-licensed HSTX example.
Bundled libraries retain their original license notices.
