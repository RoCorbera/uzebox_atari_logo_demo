# Licensing for `uzebox_atari_logo_demo`

- **Repository:** <https://github.com/RoCorbera/uzebox_atari_logo_demo>
- **Author:** Rodrigo Corbera (<rocorbera@gmail.com>)
- **Full license text:** [`COPYING`](COPYING) (GNU General Public License v3.0)

This repository builds a **Uzebox** `.uze` ROM: AVR firmware that links the official **Uzebox kernel** with the bundled `video_mode_160x192` video mode and the Atari Rainbow Logo demo. Source code licensing follows the upstream Uzebox project (**GNU GPL version 3 or later**, `GPL-3.0-or-later`).

## Quick reference

| Component | Location | License | Notes |
| --- | --- | --- | --- |
| Uzebox kernel | External [`Uzebox/uzebox`](https://github.com/Uzebox/uzebox) `kernel/` | **GPL-3.0-or-later** | Julian Skidmore et al. |
| Custom video mode | `video_mode_160x192/` | **GPL-3.0-or-later** | Derivative of Barbarian **`sfa2`** ([`weber21w/Barbarian`](https://github.com/weber21w/Barbarian)) by Lee Weber; see [`video_mode_160x192/README.md`](video_mode_160x192/README.md) |
| Demo source code | `atari_logo.c`, `atari_logo_art.h`, `default/Makefile` | **GPL-3.0-or-later** | Rodrigo Corbera (<rocorbera@gmail.com>) |
| Full license text | [`COPYING`](COPYING) | **GPL-3.0** | Verbatim GNU General Public License v3 |

## Obligations when sharing ROMs

When you distribute a `.uze` or `.hex` binary built from this repository, GPL-3.0 requires you to:

1. State that the program is under **GPL-3.0-or-later** and include or point to [`COPYING`](COPYING).
2. Provide **corresponding source** for the exact binary (including `video_mode_160x192`, demo sources, Makefile, and the Uzebox kernel version used).
3. Preserve all copyright, attribution, and license notices in the source files.

## Trademarks

The GPL-3.0-or-later license applies **only to the source code** in this repository and grants no rights in the **ATARI** trademark, wordmark, or "Fuji" emblem. See the **Trademark & Legal Disclaimer** section in [`README.md`](README.md).

## SPDX

`SPDX-License-Identifier: GPL-3.0-or-later`
