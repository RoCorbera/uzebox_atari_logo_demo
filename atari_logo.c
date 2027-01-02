/*
 * Atari Rainbow Fuji Logo Demo for video_mode_160x192.
 *
 * Compact, exact-proportion (74x138 -> 0.858:1 on a 4:3 display) Atari Fuji
 * emblem + anti-aliased "ATARI" lettering utilizing vertical palette sections:
 *   - Palettes 0..13 (14 vertical sections, 7 scanlines each = 98 Fuji lines):
 *       Each Fuji scanline owns TWO dedicated color slots:
 *         * slot_full = (i % 7) * 2 + 1  (full ribbed rainbow color)
 *         * slot_aa   = (i % 7) * 2 + 2  (darker edge anti-aliasing)
 *   - Palette 15 (bottom vertical section = 37 "ATARI" lines):
 *       8-level neutral greyscale ramp (0x00..0xFF) for smooth anti-aliased
 *       letter corners and diagonals.
 *   - 60 Hz color cycling with ZERO runtime SPI RAM writes!
 *
 * Controls:
 *   - UP / DOWN : change rainbow scroll direction
 *   - A / B     : toggle smooth scanline flow vs. stepped bar cycle
 *   - START     : pause / resume color cycling
 *
 * GPL-3.0-or-later (source code only; see trademark notice below).
 *
 * Trademark notice: "ATARI" and the Fuji emblem are trademarks of
 * Atari Interactive, Inc. and/or its affiliates. This is an unofficial,
 * non-commercial fan-made demo with no affiliation to or endorsement by
 * Atari. See README.md ("Trademark & Legal Disclaimer").
 */
#include <stdbool.h>
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <uzebox.h>
#include <spiram.h>
#include "atari_logo_art.h"

/* Stella NTSC palette, hue-major: index = hue * 8 + luminance (16 hues x 8 lum). */
static const u8 atariNtsc[][3] PROGMEM = {
	{0x00,0x00,0x00},{0x4A,0x4A,0x4A},{0x6F,0x6F,0x6F},{0x8E,0x8E,0x8E},
	{0xAA,0xAA,0xAA},{0xC0,0xC0,0xC0},{0xD6,0xD6,0xD6},{0xEC,0xEC,0xEC},
	{0x48,0x48,0x00},{0x69,0x69,0x0F},{0x86,0x86,0x1D},{0xA2,0xA2,0x2A},
	{0xBB,0xBB,0x35},{0xD2,0xD2,0x40},{0xE8,0xE8,0x4A},{0xFC,0xFC,0x54},
	{0x7C,0x2C,0x00},{0x90,0x48,0x11},{0xA2,0x62,0x21},{0xB4,0x7A,0x30},
	{0xC3,0x90,0x3D},{0xD2,0xA4,0x4A},{0xDF,0xB7,0x55},{0xEC,0xC8,0x60},
	{0x90,0x1C,0x00},{0xA3,0x39,0x15},{0xB5,0x53,0x28},{0xC6,0x6C,0x3A},
	{0xD5,0x82,0x4A},{0xE3,0x97,0x59},{0xF0,0xAA,0x67},{0xFC,0xBC,0x74},
	{0x94,0x00,0x00},{0xA7,0x1A,0x1A},{0xB8,0x32,0x32},{0xC8,0x48,0x48},
	{0xD6,0x5C,0x5C},{0xE4,0x6F,0x6F},{0xF0,0x80,0x80},{0xFC,0x90,0x90},
	{0x84,0x00,0x64},{0x97,0x19,0x7A},{0xA8,0x30,0x8F},{0xB8,0x46,0xA2},
	{0xC6,0x59,0xB3},{0xD4,0x6C,0xC3},{0xE0,0x7C,0xD2},{0xEC,0x8C,0xE0},
	{0x50,0x00,0x84},{0x68,0x19,0x9A},{0x7D,0x30,0xAD},{0x92,0x46,0xC0},
	{0xA4,0x59,0xD0},{0xB5,0x6C,0xE0},{0xC5,0x7C,0xEE},{0xD4,0x8C,0xFC},
	{0x14,0x00,0x90},{0x33,0x1A,0xA3},{0x4E,0x32,0xB5},{0x68,0x48,0xC6},
	{0x7F,0x5C,0xD5},{0x95,0x6F,0xE3},{0xA9,0x80,0xF0},{0xBC,0x90,0xFC},
	{0x00,0x00,0x94},{0x18,0x1A,0xA7},{0x2D,0x32,0xB8},{0x42,0x48,0xC8},
	{0x54,0x5C,0xD6},{0x65,0x6F,0xE4},{0x75,0x80,0xF0},{0x84,0x90,0xFC},
	{0x00,0x1C,0x88},{0x18,0x3B,0x9D},{0x2D,0x57,0xB0},{0x42,0x72,0xC2},
	{0x54,0x8A,0xD2},{0x65,0xA0,0xE1},{0x75,0xB5,0xEF},{0x84,0xC8,0xFC},
	{0x00,0x30,0x64},{0x18,0x50,0x80},{0x2D,0x6D,0x98},{0x42,0x88,0xB0},
	{0x54,0xA0,0xC5},{0x65,0xB7,0xD9},{0x75,0xCC,0xEB},{0x84,0xE0,0xFC},
	{0x00,0x40,0x30},{0x18,0x62,0x4E},{0x2D,0x81,0x69},{0x42,0x9E,0x82},
	{0x54,0xB8,0x99},{0x65,0xD1,0xAE},{0x75,0xE7,0xC2},{0x84,0xFC,0xD4},
	{0x00,0x44,0x00},{0x1A,0x66,0x1A},{0x32,0x84,0x32},{0x48,0xA0,0x48},
	{0x5C,0xBA,0x5C},{0x6F,0xD2,0x6F},{0x80,0xE8,0x80},{0x90,0xFC,0x90},
	{0x14,0x3C,0x00},{0x35,0x5F,0x18},{0x52,0x7E,0x2D},{0x6E,0x9C,0x42},
	{0x87,0xB7,0x54},{0x9E,0xD0,0x65},{0xB4,0xE7,0x75},{0xC8,0xFC,0x84},
	{0x30,0x38,0x00},{0x50,0x59,0x16},{0x6D,0x76,0x2B},{0x88,0x92,0x3E},
	{0xA0,0xAB,0x4F},{0xB7,0xC2,0x5F},{0xCC,0xD8,0x6E},{0xE0,0xEC,0x7C},
	{0x48,0x2C,0x00},{0x69,0x4D,0x14},{0x86,0x6A,0x26},{0xA2,0x86,0x38},
	{0xBB,0x9F,0x47},{0xD2,0xB6,0x56},{0xE8,0xCC,0x63},{0xFC,0xE0,0x70}
};

/* Chromatic rainbow order matching the reference Atari Fuji gradient */
static const u8 rainbowHues[15] PROGMEM = {
	15, 1, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2
};

/* 8-step neutral Uzebox BBGGGRRR greyscale ramp for smooth "ATARI" anti-aliasing */
static const u8 aaGreyRamp[8] PROGMEM = {
	0x00, 0x49, 0x52, 0x9B, 0xA4, 0xAD, 0xF6, 0xFF
};

static u8 AtariToUzebox(u8 index) {
	u8 r = pgm_read_byte(&atariNtsc[index][0]);
	u8 g = pgm_read_byte(&atariNtsc[index][1]);
	u8 b = pgm_read_byte(&atariNtsc[index][2]);
	return (u8)(((b >> 6) << 6) | ((g >> 5) << 3) | (r >> 5));
}

static inline void SetRowPixel(u8 *row, u8 x, u8 slot) {
	if (x >= 160) return;
	u8 bx = x >> 1;
	if (x & 1) row[bx] = (u8)((row[bx] & 0xF0) | (slot & 0x0F));
	else       row[bx] = (u8)((row[bx] & 0x0F) | ((slot & 0x0F) << 4));
}

static void DrawAtariLogo(void) {
	u8 row[80];
	u8 line, x;

	/* Black background on slot 0 of all 16 palettes */
	for (u8 p = 0; p < 16; p++) {
		Sfa2SetColor(p, 0, 0x00);
	}
	/* Palette 15: 8-level anti-aliased greyscale ramp for "ATARI" lettering */
	for (u8 g = 0; g < 8; g++) {
		Sfa2SetColor(15, g, pgm_read_byte(&aaGreyRamp[g]));
	}

	/* Default all scanlines to palette 15 (black margins + AA greyscale text) */
	for (line = 0; line < 192; line++) {
		Sfa2SetLinePalette(line, 15);
	}

	/* 1. Draw anti-aliased Fuji emblem across 14 vertical palette sections (palettes 0..13) */
	for (u8 i = 0; i < FUJI_LINES; i++) {
		u8 y = (u8)(LOGO_Y0 + i);
		u8 pal      = (u8)(i / 7);             /* 14 vertical sections: palettes 0..13 */
		u8 slotFull = (u8)((i % 7) * 2 + 1);   /* odd slots 1,3,5,7,9,11,13 */
		u8 slotAA   = (u8)(slotFull + 1);      /* even slots 2,4,6,8,10,12,14 */
		Sfa2SetLinePalette(y, pal);

		for (x = 0; x < 80; x++) row[x] = 0x00;

		for (u8 b = 0; b < FUJI_BYTES; b++) {
			u8 packed = pgm_read_byte(&fujiBitmap[i][b]);
			if (!packed) continue;
			u8 baseX = (u8)(LOGO_X0 + (b << 2));
			for (u8 k = 0; k < 4; k++) {
				u8 code = (u8)((packed >> (6 - (k << 1))) & 0x03);
				if (code == 2)      SetRowPixel(row, (u8)(baseX + k), slotFull);
				else if (code == 1) SetRowPixel(row, (u8)(baseX + k), slotAA);
			}
		}

		SpiRamWriteFrom(0, (u16)y * 80, row, 80);
	}

	/* 2. Draw anti-aliased 8-level greyscale "ATARI" lettering in bottom palette section (pal 15) */
	for (u8 i = 0; i < TEXT_LINES; i++) {
		u8 y = (u8)(TEXT_Y0 + i);
		for (x = 0; x < 80; x++) row[x] = 0x00;

		for (u8 b = 0; b < TEXT_BYTES; b++) {
			u8 packed = pgm_read_byte(&textBitmap[i][b]);
			if (!packed) continue;
			u8 px = (u8)(LOGO_X0 + (b << 1));
			u8 hi = (u8)(packed >> 4);
			u8 lo = (u8)(packed & 0x0F);
			if (hi) SetRowPixel(row, px, hi);
			if (lo) SetRowPixel(row, (u8)(px + 1), lo);
		}

		SpiRamWriteFrom(0, (u16)y * 80, row, 80);
	}
}

/*
 * Update all 98 Fuji scanline color pairs (full + AA edge) across palettes 0..13
 * in palette RAM (zero SPI RAM writes at runtime!).
 */
static void UpdateRainbowPalette(u8 phase, bool stepped) {
	for (u8 i = 0; i < FUJI_LINES; i++) {
		u8 pal      = (u8)(i / 7);
		u8 slotFull = (u8)((i % 7) * 2 + 1);
		u8 slotAA   = (u8)(slotFull + 1);
		u8 lum      = pgm_read_byte(&fujiRowLum[i]);

		u8 hueIdx;
		if (stepped) {
			hueIdx = (u8)(((i / 7) + (phase / 7)) % 15);
		} else {
			hueIdx = (u8)(((i + phase) / 7) % 15);
		}

		u8 hue = pgm_read_byte(&rainbowHues[hueIdx]);
		if (lum == 0) {
			Sfa2SetColor(pal, slotFull, 0x00);
			Sfa2SetColor(pal, slotAA,   0x00);
		} else {
			u8 aaLum = (u8)(lum >> 1);
			Sfa2SetColor(pal, slotFull, AtariToUzebox((u8)((hue << 3) | lum)));
			Sfa2SetColor(pal, slotAA,   AtariToUzebox((u8)((hue << 3) | aaLum)));
		}
	}
}

int main(void) {
	SetRenderingParameters(FIRST_RENDER_LINE, 0);
	SpiRamInit();
	Sfa2Clear(0);

	DrawAtariLogo();
	UpdateRainbowPalette(0, false);

	/* Enable 192-line NTSC scanout during VBLANK so the first active frame is
	 * well-formed on any real hardware.
	 * Wait on GetVsyncCounter() because SYNC_FLAG_VSYNC is only set by
	 * sfa2_frame_end (skipped while render_lines_count == 0). */
	{
		u16 v = GetVsyncCounter();
		while (GetVsyncCounter() == v) {}
	}
	SetRenderingParameters(FIRST_RENDER_LINE, FRAME_LINES);

	u8 phase = 0;
	int8_t dir = -1;     /* Default: rainbow flows downward through the Fuji emblem */
	bool stepped = false;
	bool paused = false;
	u16 prevPad = 0;

	while (1) {
		WaitVsync(1);

		u16 pad = ReadJoypad(0);
		u16 pressed = (u16)(pad & ~prevPad);
		prevPad = pad;

		if (pressed & BTN_START) paused = !paused;
		if (pressed & (BTN_A | BTN_B)) stepped = !stepped;
		if (pressed & BTN_UP)   dir = 1;
		if (pressed & BTN_DOWN) dir = -1;

		/* Advance rainbow every 60 Hz frame */
		if (!paused) {
			if (dir > 0) {
				if (++phase >= 105) phase = 0;
			} else {
				if (phase == 0) phase = 104;
				else phase--;
			}
			UpdateRainbowPalette(phase, stepped);
		}
	}
}
