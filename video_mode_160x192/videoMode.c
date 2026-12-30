/*
 * 160x192 packed 4 bpp SPI RAM mode, derived from Barbarian sfa2.
 * GPL-3.0-or-later.
 *
 * Included directly by the Uzebox kernel through VMODE_C_SOURCE.
 * Manages the 16x16 RAM palette bank, the 96-byte per-scanline palette LUT
 * (2 scanlines per byte: high nibble = even line, low nibble = odd line),
 * and basic SPI RAM framebuffer helpers.
 */
#include <spiram.h>

/* Dummy 1-byte VRAM required by kernel symbols; framebuffer lives in SPI RAM. */
unsigned char vram[VRAM_SIZE];

/* 16 independent palettes of 16 Uzebox BBGGGRRR colors each (256 bytes RAM). */
u8 sfa2_palettes[16][16];
const u8 *sfa2_palette = &sfa2_palettes[0][0];

/* Packed 4-bit palette selector per scanline (192 lines / 2 = 96 bytes RAM). */
u8 sfa2_palette_lut[96];
static u8 sfa2_palette_used[16];

void InitializeVideoMode(void){
	u8 p, i;
	sfa2_palette = &sfa2_palettes[0][0];
	for(p = 0; p < 16; p++){
		sfa2_palette_used[p] = 0;
		for(i = 0; i < 16; i++)
			sfa2_palettes[p][i] = 0;
	}
	for(i = 0; i < 96; i++)
		sfa2_palette_lut[i] = 0;
}

void DisplayLogo(void){
}

void VideoModeVsync(void){
}

void ClearVram(void){
	Sfa2Clear(0);
}

void Sfa2SetColor(u8 palette, u8 index, u8 color){
	if(palette >= 16 || index >= 16)
		return;
	sfa2_palettes[palette][index] = color;
	if(index >= sfa2_palette_used[palette])
		sfa2_palette_used[palette] = (u8)(index + 1);
}

u8 Sfa2AddColor(u8 palette, u8 color){
	u8 i;
	u8 used;

	if(palette >= 16)
		return 0xff;
	used = sfa2_palette_used[palette];
	for(i = 0; i < used; i++){
		if(sfa2_palettes[palette][i] == color)
			return i;
	}
	if(used >= 16)
		return 0xff;
	sfa2_palettes[palette][used] = color;
	sfa2_palette_used[palette] = (u8)(used + 1);
	return used;
}

void Sfa2SetPalette(u8 palette, const u8 *colors){
	u8 i;
	if(palette >= 16 || colors == 0)
		return;
	for(i = 0; i < 16; i++)
		sfa2_palettes[palette][i] = colors[i];
	sfa2_palette_used[palette] = 16;
}

static void Sfa2WriteLutNibble(u8 line, u8 palette){
	u8 *slot = &sfa2_palette_lut[line >> 1];
	palette &= 15;
	if((line & 1) == 0)
		*slot = (u8)((*slot & 0x0f) | (palette << 4));
	else
		*slot = (u8)((*slot & 0xf0) | palette);
}

void Sfa2SetLinePalette(u8 line, u8 palette){
	if(line >= 192)
		return;
	Sfa2WriteLutNibble(line, palette);
}

void Sfa2SetLinePaletteRange(u8 first, u8 last, u8 palette){
	u8 line;
	if(first > last)
		return;
	if(last >= 192)
		last = 191;
	for(line = first; line <= last; line++)
		Sfa2WriteLutNibble(line, palette);
}

void Sfa2Clear(u8 color){
	u8 row[80];
	u8 packed = (u8)(((color & 15) << 4) | (color & 15));
	u8 y;
	u8 x;
	for(x = 0; x < 80; x++)
		row[x] = packed;
	for(y = 0; y < 192; y++)
		SpiRamWriteFrom(0, (u16)y * 80, row, 80);
}

void Sfa2BlitBitmap(int x, int y, u8 width, u8 height, const u8 *bitmap, u8 color){
	u8 span[80];
	u8 srcRowBytes;
	u8 colorHi;
	int row;

	if(bitmap == 0 || width == 0 || height == 0)
		return;

	color &= 15;
	colorHi = (u8)(color << 4);
	srcRowBytes = (u8)((width + 7) >> 3);

	for(row = 0; row < height; row++){
		int py = y + row;
		int px;
		int left;
		int right;
		u16 addr;
		u8 bytes;
		const u8 *src;

		if(py < 0 || py >= 192)
			continue;

		left = x;
		right = x + width;
		if(left < 0)
			left = 0;
		if(right > 160)
			right = 160;
		if(left >= right)
			continue;

		addr = (u16)py * 80 + (u16)(left >> 1);
		bytes = (u8)(((right + 1) >> 1) - (left >> 1));
		SpiRamReadInto(0, addr, span, bytes);

		src = bitmap + (u16)row * srcRowBytes;
		for(px = left; px < right; px++){
			int sx = px - x;
			u8 bit = (u8)(src[sx >> 3] & (0x80 >> (sx & 7)));
			u8 *cell;
			if(bit == 0)
				continue;
			cell = &span[(px >> 1) - (left >> 1)];
			if(px & 1)
				*cell = (u8)((*cell & 0xf0) | color);
			else
				*cell = (u8)((*cell & 0x0f) | colorHi);
		}
		SpiRamWriteFrom(0, addr, span, bytes);
	}
}
