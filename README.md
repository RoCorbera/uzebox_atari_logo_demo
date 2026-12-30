# Atari Rainbow Logo — Uzebox `160x192` Video Mode Demo

A self-contained Uzebox demo showcasing the custom **`video_mode_160x192`** (160×192, 4-bpp SPI RAM framebuffer with 16 per-scanline palettes) by rendering the classic ribbed **Atari Fuji** emblem with **60 Hz vertical rainbow palette cycling** and **8-level greyscale anti-aliased `"ATARI"` lettering** — with **zero SPI RAM writes at runtime**.

![Atari Rainbow Logo Demo Screenshot](docs/screenshot.png)

---

## Controls

| Button | Action |
| --- | --- |
| **UP / DOWN** | Reverse rainbow scroll direction (upward / downward) |
| **A / B** | Toggle smooth scanline-by-scanline rainbow flow vs. stepped ribbed-bar cycling |
| **START** | Pause / resume color cycling |

---

## Repository Layout

This folder is completely self-contained and only requires the standard [Uzebox kernel](https://github.com/Uzebox/uzebox) (`avr-gcc` + `packrom`) to build:

```text
uzebox_atari_logo_demo/
├── atari_logo.c           # Main demo source (heavily commented)
├── atari_logo_art.h       # Pre-baked 74x138 aspect-compensated AA Fuji + AA greyscale "ATARI"
├── gameinfo.properties    # Uzebox ROM metadata for packrom
├── docs/
│   └── screenshot.png     # Demo screenshot
├── README.md              # This document
├── LICENSE.md             # Licensing summary & upstream credits
├── COPYING                # Full GNU GPL v3.0 license text
├── default/
│   ├── Makefile           # Builds atari_logo.elf, .hex, .lss, and .uze
│   ├── atari_logo.hex     # Pre-built Intel HEX image
│   └── atari_logo.uze     # Pre-built Uzebox ROM
└── video_mode_160x192/    # Bundled 160x192 4-bpp SPI RAM video mode (GPL-3.0-or-later)
    ├── scanout.s          # 9-cycle/pixel AVR scanline renderer (sfa2_video)
    ├── videoMode.c        # Framebuffer clear, 1-bit blitter, palette & LUT helpers
    ├── videoMode.h        # Public C API
    ├── videoMode.def.h    # Resolution & kernel macro definitions
    ├── README.md          # Video mode technical notes & upstream attribution
    └── LICENSE            # GPL-3.0-or-later pointer to ../COPYING & ../LICENSE.md
```

---

## How `video_mode_160x192` Works

`video_mode_160x192` is a **160×192, 4-bits-per-pixel** linear framebuffer mode stored in **external SPI RAM** (15,360 bytes = 192 scanlines × 80 bytes/line, 2 pixels packed per byte: high nibble = even X, low nibble = odd X).

```text
  Game (C)                    Scanout (scanout.s)              NTSC TV (Uzebox)
  ------------------------    -----------------------------    ----------------
  sfa2_palettes[16][16]  -->  16-color work palette (RAM)  --> PORTC (BBGGGRRR)
  sfa2_palette_lut[96]   -->  picks palette 0..15 per line
  SPI RAM bank 0 (0..15359)   streams 80 bytes/line via SPDR
```

- **9 AVR cycles per pixel** (`160 × 9 = 1,440` active cycles per scanline, matching Mode 3 / `sfa2` horizontal timing).
- **16 independent 16-color palettes** (`sfa2_palettes[16][16]`, 256 bytes of RAM) storing Uzebox **`BBGGGRRR`** color bytes.
- **Per-scanline palette selection** (`sfa2_palette_lut[96]`, 2 scanlines packed per byte) lets any scanline choose any of the 16 palettes — enabling **up to 256 simultaneous on-screen colors** across vertical bands without touching SPI RAM!

### Differences from Parent Mode (`sfa` / Barbarian `sfa2`)

`video_mode_160x192` is derived from the **`sfa2`** SPI RAM scanout loop in [Barbarian for Uzebox](https://github.com/weber21w/Barbarian) (`platform/sfa2/`) by [Lee Weber](https://github.com/weber21w) (`weber21w`), adapted for general-purpose Atari-style 160×192 games and demos:

| Feature | Parent `sfa` / `sfa2` (Barbarian) | `video_mode_160x192` |
| --- | --- | --- |
| **Resolution** | Tailored to Barbarian's playfield | Fixed **160×192** (`FIRST_RENDER_LINE = 36`, `FRAME_LINES = 192`) |
| **Palettes** | Single / game-specific palette handling | **16 general-purpose 16-color palettes** (`sfa2_palettes[16][16]`) |
| **Per-scanline palette switching** | Hardcoded / game-specific splits | General-purpose **per-scanline LUT** (`sfa2_palette_lut[96]`) via `Sfa2SetLinePalette()` / `Sfa2SetLinePaletteRange()` |
| **Public C API** | Coupled to game internals | Clean standalone C API (`videoMode.h`: `Sfa2Clear`, `Sfa2SetColor`, `Sfa2SetPalette`, `Sfa2AddColor`, `Sfa2SetLinePalette`, `Sfa2BlitBitmap`) |
| **Kernel integration** | Custom build wiring | Drop-in `VIDEO_MODE=0` + `-DVIDEO_MODE_PATH=...` external video mode |

---

## Public C API Reference (`video_mode_160x192/videoMode.h`)

| Function | Description |
| --- | --- |
| `void Sfa2SetColor(u8 palette, u8 index, u8 color)` | Set color `index` (`0..15`) in `palette` (`0..15`) to a Uzebox `BBGGGRRR` byte. Safe to call during VBLANK (RAM only, zero SPI traffic). |
| `void Sfa2SetPalette(u8 palette, const u8 *colors)` | Copy 16 `BBGGGRRR` color bytes into `palette` (`0..15`). |
| `u8 Sfa2AddColor(u8 palette, u8 color)` | Find or allocate a slot for `color` in `palette`; returns slot `0..15` or `0xFF` if full. |
| `void Sfa2SetLinePalette(u8 line, u8 palette)` | Assign `palette` (`0..15`) to scanline `line` (`0..191`). |
| `void Sfa2SetLinePaletteRange(u8 first, u8 last, u8 palette)` | Assign `palette` (`0..15`) to inclusive scanlines `first..last`. |
| `void Sfa2Clear(u8 color)` | Fill the entire 160×192 SPI RAM framebuffer with 4-bit palette index `color` (`0..15`). Call while rendering is disabled (`render_lines_count == 0`). |
| `void Sfa2BlitBitmap(int x, int y, u8 w, u8 h, const u8 *bmp, u8 color)` | Draw a 1-bit MSB-first bitmap into SPI RAM using palette index `color` (`0` bits leave existing pixels untouched). |

**Important SPI RAM rule**: Because the scanout assembly streams directly from SPI RAM during active video, perform bulk framebuffer writes (`Sfa2Clear`, `SpiRamWriteFrom`) either **at boot with rendering disabled** (`SetRenderingParameters(FIRST_RENDER_LINE, 0)`) or **strictly inside VBLANK** right after `WaitVsync(1)`. Palette updates (`Sfa2SetColor`, `Sfa2SetLinePalette`) only touch internal AVR RAM and are always fast and safe.

---

## How the Atari Rainbow Logo Demo Applies This Mode

`atari_logo.c` demonstrates three key techniques of `video_mode_160x192`:

1. **Aspect-Ratio Compensation (`160x192` on 4:3)**:
   - On a standard 4:3 NTSC display, `160x192` pixels are **1.6× wider than they are tall** (`(4/3) / (160/192) = 1.60`).
   - The logo artwork (`atari_logo_art.h`) is pre-scaled to **74×138** logical pixels (centered at `x = 43..116, y = 27..164`), which renders at `74 × 1.60 / 138 = 0.858:1` — matching the classic Atari logo's proportions.

2. **Vertical Palette Sections + Per-Scanline Edge Anti-Aliasing (Palettes `0..13`)**:
   - The Fuji emblem spans **98 scanlines** (`y = 27..124`), partitioned into **14 vertical palette sections** (`palettes 0..13`, 7 scanlines per palette).
   - Slot `0` is always black (`0x00`). The remaining 14 slots (`1..14`) give **every single Fuji scanline two dedicated color slots**:
     - `slotFull = (i % 7) * 2 + 1` — full ribbed rainbow interior color
     - `slotAA   = (i % 7) * 2 + 2` — half-luminance (`lum >> 1`) edge anti-aliasing for smooth curved wings
   - Every 60 Hz frame, `UpdateRainbowPalette()` updates all 98 `(slotFull, slotAA)` pairs in AVR RAM using the 15-hue Stella NTSC palette (`atariNtsc`) and the pre-sampled ribbed 3D highlight-to-shadow luminance profile (`fujiRowLum[98]`). **Zero SPI RAM writes happen after boot.**

3. **Dedicated Anti-Aliased Greyscale Text Section (Palette `15`)**:
   - The bottom vertical section (`y = 128..164`, 37 scanlines) switches to **Palette `15`**, loaded with an **8-level neutral Uzebox greyscale ramp** (`0x00, 0x49, 0x52, 0x9B, 0xA4, 0xAD, 0xF6, 0xFF`).
   - The `"ATARI"` lettering (`textBitmap[37][37]`, 4-bpp) uses all 8 grey levels to smooth diagonal strokes and rounded corners.

---

## Building

Set `KERNEL_DIR` (path to the Uzebox `kernel/` folder) and `UZEBIN_DIR` (path to `packrom`) for your environment, then run `make` inside `default/`:

```bash
cd default
make KERNEL_DIR=/path/to/uzebox/kernel UZEBIN_DIR=/path/to/packrom/
```

This produces `default/atari_logo.uze` ready to run on real Uzebox hardware (with SPI RAM) or the **CUzeBox** emulator.

---

## Author & Repository

- **Author:** Rodrigo Corbera (<rocorbera@gmail.com>)
- **Repository:** <https://github.com/RoCorbera/uzebox_atari_logo_demo>

---

## License

`atari_logo.c`, `atari_logo_art.h`, and `video_mode_160x192/*` are licensed under **GPL-3.0-or-later**. See [`LICENSE.md`](LICENSE.md) for the licensing summary and upstream credits, and [`COPYING`](COPYING) for the full GNU General Public License v3.0 text.

---

## Trademark & Legal Disclaimer

**ATARI**, the **ATARI** wordmark, and the **"Fuji" symbol** (the three-pronged emblem rendered by this demo) are trademarks and/or registered trademarks of **Atari Interactive, Inc.** and/or its affiliated companies. All rights in those marks, and in the logo artwork itself, belong exclusively to their respective owner(s).

This project is an **unofficial, non-commercial, fan-made demonstration** created solely for educational, historical, and technical-artistic purposes — to showcase the Uzebox `video_mode_160x192` video mode. It is **not affiliated with, endorsed by, sponsored by, or approved by Atari Interactive, Inc. or any other Atari company**, and **no ownership rights in the Atari name or logo are claimed** by the author(s) of this project.

References to the Atari name and logo in this repository and demo are descriptive only, to identify the artwork being reproduced for demonstration purposes. The **GPL-3.0-or-later** license above applies **only to the source code** in this repository; it grants **no rights whatsoever** in the Atari trademarks or logo artwork, and the demo/ROM must not be distributed in any way that could imply endorsement by, or affiliation with, Atari.

If you are a representative of the rights holder and have any concerns about this project, please contact Rodrigo Corbera (<rocorbera@gmail.com>) so the matter can be addressed promptly.
