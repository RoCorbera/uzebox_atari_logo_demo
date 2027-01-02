# `video_mode_160x192` — 160×192 SPI framebuffer mode

Custom Uzebox 160×192 video mode: **160×192** pixels, **4 bits per pixel** (16 palette indices), framebuffer in **external SPI RAM**, and a **per-scanline palette lookup table**. Output timing matches Barbarian’s **Mode 3 / `sfa2`** scanout cadence (nine AVR cycles per pixel, 1440 cycles of active picture per line).

## Derivative work

This mode is a **derivative work** of the Uzebox ecosystem:

| Upstream | Role |
| --- | --- |
| [Barbarian for Uzebox](https://github.com/weber21w/Barbarian) — `platform/sfa2/` (`scanout.s`, `videoMode.c`, `videoMode.h`, `videoMode.def.h`), by [Lee Weber](https://github.com/weber21w) (`weber21w`), **GPL-3.0** | The original **`sfa2`** packed-SPI scanout this mode is adapted from: scanline timing, SPI streaming, and the 9-cycle-per-pixel inner loop. All credit for that design and inner loop goes to Lee Weber. |
| [Uzebox kernel](https://github.com/Uzebox/uzebox) ([Uzebox](https://uzebox.org)) — Alec Bourque et al., **GPL-3.0-or-later** | Builds, vsync, sound, joypad; includes `uzeboxVideoEngineCore.s` and SPI RAM helpers |

Adaptation notes: the upstream `sfa2` code is generalized here — width fixed at 160 pixels, symbols renamed (`walk_*` → `sfa2_*`), game-specific assets/HUD/network coupling removed, and sixteen palettes plus a per-scanline palette LUT added. The 9-cycle pixel loop and overall scanout structure are preserved from upstream.

Files in this folder (`scanout.s`, `videoMode.c`, `videoMode.h`, `videoMode.def.h`) are licensed under **GPL-3.0-or-later** (see headers and [`../COPYING`](../COPYING)). When you ship a `.uze` ROM that links this mode with the Uzebox kernel, the combined work must follow the GPL-3.0 obligations for that distribution.

## How it fits on screen

Constants live in `videoMode.def.h`:

| Symbol | Value | Meaning |
| --- | --- | --- |
| `SFA2_WIDTH` | 160 | Horizontal resolution |
| `SFA2_HEIGHT` / `FRAME_LINES` | 192 | Visible lines |
| `FIRST_RENDER_LINE` | 36 | First line drawn in the NTSC field |
| `CYCLES_PER_PIXELS` | 9 | Match Mode 3 line budget |
| `SFA2_ROW_BYTES` | 80 | Two 4-bit pixels per byte |
| `SFA2_FRAME_BYTES` | 15 360 | Full framebuffer size |

## Data paths

```text
  Game (C)                    Scanout (ASM)                 NTSC TV (Uzebox)
  ----------                  -------------                 ----------------
  sfa2_palettes[16][16]  -->  sfa2_work_palette (per line) --> PORTC (DAC color)
  sfa2_palette_lut[96]   -->  palette pick for scanline r9
  SPI RAM bank 0         -->  SPDR byte stream           --> nibble -> palette index
```

1. **Framebuffer** — Packed nibbles in SPI RAM (bank 0, base 0). Even and odd pixels share one byte; the blitter in `videoMode.c` reads and writes nibbles without disturbing the other pixel in the pair.

2. **Palettes** — Sixteen independent palettes of sixteen colors each. Colors are Uzebox **`BBGGGRRR`** bytes. `sfa2_palette_lut` holds one 4-bit palette index per rendered scanline (two scanlines packed per byte, so 96 bytes cover all 192 lines). `Sfa2SetLinePalette` / `Sfa2SetLinePaletteRange` update the LUT; for example, the Atari Rainbow Logo demo assigns palettes `0..13` across 14 vertical Fuji sections (`y = 27..124`) and switches to palette `15` for the anti-aliased `"ATARI"` lettering (`y = 128..164`).

3. **Scanout** — `sfa2_video` in `scanout.s` is the kernel entry (`VMODE_FUNC`). Each line: prepare the 16-entry work palette from `sfa2_palette_lut[line]`, stream one row from SPI RAM, and for each byte emit two pixels through the palette with the same **9-cycle** timing as stock `sfa2`. The inner loop is derived from Barbarian’s scanout; width and palette handling are extended for 160 pixels and the LUT.

## Game API

Declared in `videoMode.h` and implemented in `videoMode.c`:

| Function | Purpose |
| --- | --- |
| `Sfa2Clear(color)` | Fill framebuffer with one palette index |
| `Sfa2BlitBitmap(x, y, w, h, bitmap, color)` | 1-bit mask blit; MSB is leftmost; 1 = write `color`, 0 = leave pixel |
| `Sfa2SetColor` / `Sfa2SetPalette` / `Sfa2AddColor` | Palette management |
| `Sfa2SetLinePalette` / `Sfa2SetLinePaletteRange` | Per-scanline palette selection |

Kernel hooks implemented here: `InitializeVideoMode`, `ClearVram`, `DisplayLogo` (empty), `VideoModeVsync` (empty).

## Mandatory Boot Blanking & VSYNC Synchronization Rule

Unlike standard internal-SRAM Uzebox video modes (Modes 1/2/3), `video_mode_160x192` streams every active scanline from **external SPI RAM** (`SPDR` + `PA4` CS). Because the Uzebox kernel (`uzeboxCore.c`) sets `render_lines_count = FRAME_LINES` and enables interrupts (`sei()`) **before `main()` starts**, the Timer1 video ISR is already firing `sfa2_video` at 60 Hz from line 1 of `main()`.

Initializing SPI RAM (`SpiRamInit()`) and filling the 15,360-byte framebuffer takes several frames (~400,000+ cycles). If `sfa2_video` runs during boot, it preempts `main()` mid-SPI transfer while `PA4` is already LOW and `SPDR` is busy, corrupting SPI RAM initialization and the initial screen.

Every Uzebox game, demo, or message loop using this video mode **must** follow this sequence:

1. **Blank active scanout during boot, then re-enable during VBLANK:**
   ```c
   SetRenderingParameters(FIRST_RENDER_LINE, 0); /* Keep HSYNC/VSYNC running, pause SPI scanout */
   SpiRamInit();
   /* ... initial framebuffer & palette setup ... */
   {
       /* Wait on GetVsyncCounter() — NOT WaitVsync(1)!
        * SYNC_FLAG_VSYNC is set in sfa2_frame_end, which does not run while
        * render_lines_count == 0; GetVsyncCounter() increments every VSYNC. */
       u16 v = GetVsyncCounter();
       while (GetVsyncCounter() == v) {}
   }
   SetRenderingParameters(FIRST_RENDER_LINE, FRAME_LINES);
   ```
   - Setting `render_lines_count = 0` via `SetRenderingParameters()` makes `sfa2_video` return immediately without touching the SPI bus, while keeping valid NTSC sync alive (unlike Barbarian's `sfa2`, which uses its own internal blanking/boot flag rather than `SetRenderingParameters()`).
   - Waiting on `GetVsyncCounter()` right before `SetRenderingParameters(FIRST_RENDER_LINE, FRAME_LINES)` guarantees `render_lines_count` switches during VBLANK rather than mid-frame, eliminating the single malformed boot-time VSYNC frame on any hardware (strict sync inputs may show it as a one-time vertical roll; tolerant displays may hide it).
   - **Important:** Do **not** call `WaitVsync(1)` while `render_lines_count == 0` — it polls `SYNC_FLAG_VSYNC`, which is only set by `sfa2_frame_end`, so it would hang forever. Once `FRAME_LINES` is enabled, use `WaitVsync(1)` normally in the main loop.
2. **At the start of every frame/message loop iteration:**
   Always call `WaitVsync(1)` before performing SPI RAM writes or palette updates so all framebuffer transfers stay inside the ~100,000-cycle VBLANK window and never collide with `sfa2_video` scanout.

## Build integration

Games set **`VIDEO_MODE=0`** and point the kernel at this directory:

```make
VIDEO_MODE_DIR = $(abspath ../video_mode_160x192)
KERNEL_OPTIONS = -DVIDEO_MODE=0 -DVIDEO_MODE_PATH="$(VIDEO_MODE_DIR)" ...
```

The kernel pulls in:

- `videoMode.def.h` — dimensions and `VMODE_*` macros
- `scanout.s` — included from `uzeboxVideoEngineCore.s`
- `videoMode.c` — `VMODE_C_SOURCE`

The Makefile must also compile **`spiram.s`** from the Uzebox kernel because the framebuffer lives in SPI RAM.

## Files

| File | Role |
| --- | --- |
| `videoMode.def.h` | Mode constants and kernel macro wiring |
| `videoMode.h` | Public C API |
| `videoMode.c` | Init, clear, blit, palette and LUT helpers |
| `scanout.s` | Line renderer (`sfa2_video`) |
| `README.md` | This document |
| `LICENSE` | GPL-3.0-or-later pointer to `../COPYING` and `../LICENSE.md` |

## Further reading

- Repository: [`uzebox_atari_logo_demo`](https://github.com/RoCorbera/uzebox_atari_logo_demo) — Rodrigo Corbera (<rocorbera@gmail.com>)
- Demo overview & build steps: [`../README.md`](../README.md)
- Licensing summary: [`../LICENSE.md`](../LICENSE.md)
- Full GPL-3.0 text: [`../COPYING`](../COPYING)
