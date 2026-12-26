// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * The Master System's FM for the Pi: the YM2413 through Mitsutaka Okazaki's emu2413 (2016,
 * third_party/emu2413, MIT, unmodified), behind the ESP32 version's fm.h (018e441, by the same author).
 *
 * RaspMetal: rewritten for one core. The ESP32 synthesised a frame on its other core, a frame late; at
 * 1.4 GHz the samples are simply made when smsplus's sound.c asks (fm_update, a line at a time, as for
 * the PSG), so the register writes land on the sample they fall on and the FM is not late.
 */
#include <string.h>

#include "emu2413.h"
#include "fm.h"

#define BUF_N	1024			// samples a frame, at most (22,050 Hz / 50 = 441)

static OPLL *s_opll;
static int16_t s_out[BUF_N];
static uint8_t s_reg[FM_REGS];
static uint8_t s_addr;
static fm_stats_t s_stats;

void fm_init(uint32_t clock, int rate)
{
	fm_shutdown();
	s_opll = OPLL_new(clock, (uint32_t) rate);
	OPLL_reset(s_opll);
	memset(s_out, 0, sizeof(s_out));
}

void fm_shutdown(void)
{
	if (s_opll) {
		OPLL_delete(s_opll);
		s_opll = NULL;
	}
	memset(s_reg, 0, sizeof(s_reg));
	s_addr = 0;
}

void fm_reset(void)
{
	if (s_opll) {
		OPLL_reset(s_opll);
	}
	memset(s_reg, 0, sizeof(s_reg));
	s_addr = 0;
}

void fm_write(int offset, int data)
{
	if (!s_opll) {
		return;
	}
	if (!(offset & 1)) {
		s_addr = (uint8_t) data;
	} else if (s_addr < FM_REGS) {		// the chip has no register above 0x3F
		s_reg[s_addr] = (uint8_t) data;
		OPLL_writeReg(s_opll, s_addr, (uint8_t) data);
		s_stats.writes++;
	}
}

void fm_update(int pos, int n)
{
	if (!s_opll || pos < 0) {
		return;
	}
	for (int i = pos; i < pos + n && i < BUF_N; i++) {
		const int16_t v = OPLL_calc(s_opll);
		s_out[i] = v;
		const uint32_t a = (uint32_t) (v < 0 ? -v : v);
		if (a > s_stats.peak) {
			s_stats.peak = a;
		}
	}
}

bool fm_running(void)
{
	return s_opll != NULL;
}

const int16_t *fm_frame(int n, bool heard)
{
	// this frame's samples (made as it ran); silence while the game keeps FM's output off
	if (!heard) {
		memset(s_out, 0, sizeof(int16_t) * (size_t) (n < BUF_N ? n : BUF_N));
	}
	return s_out;
}

void fm_registers(uint8_t regs[FM_REGS])
{
	memcpy(regs, s_reg, FM_REGS);
}

void fm_set_registers(const uint8_t regs[FM_REGS])
{
	if (!s_opll) {
		return;
	}
	for (int r = 0; r < FM_REGS; r++) {
		s_reg[r] = regs[r];
		OPLL_writeReg(s_opll, (uint32_t) r, regs[r]);
	}
}

void fm_take_stats(fm_stats_t *st)
{
	*st = s_stats;
	memset(&s_stats, 0, sizeof(s_stats));
}
