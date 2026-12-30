/*
 * 160x192 packed 4 bpp SPI RAM mode, derived from Barbarian sfa2.
 * GPL-3.0-or-later.
 */
#pragma once

extern const u8 *sfa2_palette;
extern u8 sfa2_palette_lut[96];
extern u8 sfa2_palettes[16][16];

/* palette is 0..15, index is 0..15, color is Uzebox BBGGGRRR. */
void Sfa2SetColor(u8 palette, u8 index, u8 color);
/* Returns the slot holding color, or 0xff when that palette is full. */
u8 Sfa2AddColor(u8 palette, u8 color);
void Sfa2SetPalette(u8 palette, const u8 *colors);
void Sfa2SetLinePalette(u8 line, u8 palette);
/* first and last are inclusive scanlines. */
void Sfa2SetLinePaletteRange(u8 first, u8 last, u8 palette);
void Sfa2Clear(u8 color);
/* 1 bit per pixel, MSB leftmost, rows padded to whole bytes.
 * A 1 bit writes color (0..15). A 0 bit leaves the framebuffer unchanged. */
void Sfa2BlitBitmap(int x, int y, u8 width, u8 height, const u8 *bitmap, u8 color);
