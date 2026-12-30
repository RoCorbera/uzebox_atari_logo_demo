/*
 * 160x192 packed 4 bpp scanout, derived from Barbarian sfa2.
 * Nine AVR clocks per pixel (1440 active cycles/line). One SPI byte holds
 * two 4-bit pixels: high nibble = left (even) pixel, low nibble = right (odd).
 * GPL-3.0-or-later.
 *
 * Included by uzeboxVideoEngineCore.s, which already defines WAIT and hsync_pulse.
 *
 * Scanline pipeline:
 *   1. Before each scanline, sfa2_prepare_palette copies the 16-byte palette
 *      selected by sfa2_palette_lut[r9] into the 256-byte-aligned
 *      sfa2_work_palette buffer so pixel lookup is a single `mov ZL` + `ld`.
 *   2. sfa2_spi_begin starts a sequential SPI RAM read at row address r7:r6
 *      and primes SPDR with the first pixel pair.
 *   3. Each 18-cycle loop iteration outputs two pixels to PORTC (9 cycles each)
 *      while clocking the next packed byte out of SPDR in parallel.
 */

.section .bss
/* 256-byte aligned so ZH is constant and ZL = 0..15 indexes the color directly. */
.balign 256
.global sfa2_work_palette
sfa2_work_palette:
	.space 16

.section .text

; r9  = current scanline
; r8  = lines remaining
; r7:r6 = SPI address of the current row
; r10 = packed pixel byte
; r2  = zero

.global sfa2_video
sfa2_video:
	lds   r16, render_lines_count
	tst   r16
	brne  sfa2_video_go
	ret
sfa2_video_go:

	clr   r2
	clr   r6
	clr   r7
	clr   r9
	ldi   r16, FRAME_LINES
	mov   r8, r16

	rcall sfa2_prepare_palette
	rcall sfa2_spi_begin
	; Kernel calls this at TCNT1=0x234. The first hsync_pulse must start
	; so its cbi lands at TCNT1=0x68 on the following line.
	WAIT  r19, 1213

sfa2_line:
	rcall hsync_pulse
	; Mode 3 starts its 1440-cycle picture at TCNT1=291.
	WAIT  r19, 21
	in    r10, _SFR_IO_ADDR(SPDR)
	out   _SFR_IO_ADDR(SPDR), r2
	nop
	nop
	nop
	nop
	; 78 pixel pairs, then two unrolled pairs. Same cadence as sfa2.
	ldi   ZH, hi8(sfa2_work_palette)
	ldi   r21, 78
sfa2_pixel_pair:
	mov   ZL, r10
	swap  ZL
	andi  ZL, 15
	ld    r16, Z
	out   _SFR_IO_ADDR(PORTC), r16
	nop
	nop
	mov   ZL, r10
	andi  ZL, 15
	ld    r16, Z
	in    r10, _SFR_IO_ADDR(SPDR)
	out   _SFR_IO_ADDR(SPDR), r2
	out   _SFR_IO_ADDR(PORTC), r16
	dec   r21
	brne  sfa2_pixel_pair

	; Pairs 78 and 79. ori keeps the 9-cycle pixel cadence after the
	; loop branch is not taken. Pair 78 reads the last SPI byte.
	mov   ZL, r10
	swap  ZL
	andi  ZL, 15
	ori   ZL, 0
	ld    r16, Z
	out   _SFR_IO_ADDR(PORTC), r16
	nop
	nop
	nop
	mov   ZL, r10
	andi  ZL, 15
	ori   ZL, 0
	ld    r16, Z
	out   _SFR_IO_ADDR(PORTC), r16
	in    r10, _SFR_IO_ADDR(SPDR)
	nop

	mov   ZL, r10
	swap  ZL
	andi  ZL, 15
	ori   ZL, 0
	ld    r16, Z
	out   _SFR_IO_ADDR(PORTC), r16
	nop
	nop
	nop
	mov   ZL, r10
	andi  ZL, 15
	ori   ZL, 0
	ld    r16, Z
	out   _SFR_IO_ADDR(PORTC), r16
	nop
	nop

	out   _SFR_IO_ADDR(PORTC), r2
	sbi   _SFR_IO_ADDR(PORTA), PA4

	dec   r8
	breq  sfa2_frame_end

	inc   r9
	ldi   r16, SFA2_ROW_BYTES
	add   r6, r16
	adc   r7, r2
	rcall sfa2_prepare_palette
	rcall sfa2_spi_begin
	WAIT  r19, 56
	rjmp  sfa2_line

sfa2_frame_end:
	WAIT  r19, 190
	rcall hsync_pulse
	lds   ZL, sync_flags
	ldi   r20, SYNC_FLAG_FIELD
	eor   ZL, r20
	ori   ZL, SYNC_FLAG_VSYNC
	sts   sync_flags, ZL
	ldi   ZL, (1<<OCF1A)
	sts   _SFR_MEM_ADDR(TIFR1), ZL
	clr   r1
	ret

; Point Z at this line's 16-color palette and X at the aligned working
; palette. High LUT nibble is the even line, low nibble is the odd line.
; The copy itself runs in the SPI command gaps.
sfa2_prepare_palette:
	mov   r16, r9
	lsr   r16
	mov   ZL, r16
	clr   ZH
	subi  ZL, lo8(-(sfa2_palette_lut))
	sbci  ZH, hi8(-(sfa2_palette_lut))
	ld    r17, Z
	sbrc  r9, 0
	rjmp  sfa2_lut_low
	swap  r17
sfa2_lut_low:
	andi  r17, 15
	swap  r17
	lds   ZL, sfa2_palette
	lds   ZH, sfa2_palette+1
	add   ZL, r17
	adc   ZH, r2
	ldi   XL, lo8(sfa2_work_palette)
	ldi   XH, hi8(sfa2_work_palette)
	ret

; 16 cycles. Placed directly after an SPI out, the following nop makes
; the next out land 18 cycles later.
.macro SFA2_COPY4
	ld    r16, Z+
	st    X+, r16
	ld    r16, Z+
	st    X+, r16
	ld    r16, Z+
	st    X+, r16
	ld    r16, Z+
	st    X+, r16
.endm

; Start a sequential SPI RAM read of the current 80-byte row, copy the
; prepared palette during the command gaps, and leave the first data
; byte ready in SPDR.
sfa2_spi_begin:
	cbi   _SFR_IO_ADDR(PORTA), PA4
	ldi   r16, 3
	out   _SFR_IO_ADDR(SPDR), r16
	SFA2_COPY4
	nop
	out   _SFR_IO_ADDR(SPDR), r2
	SFA2_COPY4
	nop
	out   _SFR_IO_ADDR(SPDR), r7
	SFA2_COPY4
	nop
	out   _SFR_IO_ADDR(SPDR), r6
	SFA2_COPY4
	nop
	ldi   r16, 0xff
	out   _SFR_IO_ADDR(SPDR), r16
	rcall sfa2_spi_wait
	ret

; 14 cycles, plus the 3-cycle rcall and the 1-cycle ret = 18 cycles
; from the preceding out to the return. The caller issues the next out
; immediately, so successive SPI bytes stay 18 clocks apart.
sfa2_spi_wait:
	ldi   r17, 3
	dec   r17
	brne  .-4
	nop
	ret
