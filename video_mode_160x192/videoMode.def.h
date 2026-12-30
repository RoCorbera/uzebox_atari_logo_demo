/*
 * 160x192 packed 4 bpp SPI RAM mode, derived from Barbarian sfa2.
 * GPL-3.0-or-later.
 *
 * Included by the Uzebox kernel via -DVIDEO_MODE=0 -DVIDEO_MODE_PATH=...
 * Configures the kernel hooks, NTSC scanline window, and framebuffer geometry.
 */
#pragma once

/* Kernel hook bindings: scanout assembly, C helpers, and public header. */
#define VMODE_ASM_SOURCE QUOTE(VIDEO_MODE_PATH/scanout.s)
#define VMODE_C_SOURCE QUOTE(VIDEO_MODE_PATH/videoMode.c)
#define VMODE_C_PROTOTYPES QUOTE(VIDEO_MODE_PATH/videoMode.h)
#define VMODE_FUNC sfa2_video

/* Logical tile grid metadata required by the Uzebox kernel (vram[] is unused). */
#define TILE_WIDTH 8
#define TILE_HEIGHT 8
#define SCREEN_TILES_H 20
#define SCREEN_TILES_V 24
#define VRAM_TILES_H 20
#define VRAM_TILES_V 24
#define VRAM_SIZE 1
#define VRAM_ADDR_SIZE 1
#define VRAM_PTR_TYPE unsigned char

/* NTSC scanline timing: 192 active lines starting at line 36, 9 cycles/pixel
 * (160 px * 9 cycles = 1440 active cycles per line, matching Mode 3 width). */
#define FIRST_RENDER_LINE 36
#define FRAME_LINES 192
#define HSYNC_USABLE_CYCLES 264
#define CYCLES_PER_PIXELS 9

/* Framebuffer geometry: 160x192 @ 4 bpp = 80 bytes/row = 15,360 bytes in SPI RAM.
 * 16 palettes of 16 colors each; 96-byte LUT stores two 4-bit palette IDs/byte. */
#define SFA2_WIDTH 160
#define SFA2_HEIGHT 192
#define SFA2_ROW_BYTES 80
#define SFA2_FRAME_BYTES 15360
#define SFA2_PALETTE_COUNT 16
#define SFA2_PALETTE_COLORS 16
#define SFA2_LUT_BYTES 96
