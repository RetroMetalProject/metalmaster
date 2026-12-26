// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * The PSG for smsplus through Mitsutaka Okazaki's emu76489: the SN76489_* functions
 * smsplus's sound.c and state.c call (sn76489.h), in place of smsplus's sound/sn76489.c.
 *
 * - emu76489 is Sega's variant: a 16-bit noise register with taps 0 and 3 (0x0009), and a tone period
 *   of 0 or 1 holding the output high, as the Master System's sampled speech needs.
 * - Its outputs are 0..4080 a channel; smsplus mixes the PSG for Maxim's SN76489, ±892 a channel. So the
 *   level is scaled (×0.437) and a DC blocker takes the offset off, per side.
 * - The context's registers follow every write; after a state load (state.c copies a saved context in)
 *   SN76489_Update sees them differ from what emu76489 was given, and writes them to it again.
 */
#include <string.h>

#include "shared.h"
#include "emu76489.h"

static SNG *s_sng;
static SN76489_Context s_ctx;
static UINT16 s_given[8];		// the registers emu76489 has
static int s_given_stereo;
static int32 s_dc_in[2], s_dc_out[2];	// the DC blocker's last input and output, per side

static void defaults(void)
{
	memset(&s_ctx, 0, sizeof(s_ctx));
	s_ctx.Mute = MUTE_ALLON;
	s_ctx.VolumeArray = VOL_FULL;
	s_ctx.PSGStereo = 0xFF;
	s_ctx.WhiteNoiseFeedback = FB_SEGAVDP;
	for (int i = 1; i < 8; i += 2) {
		s_ctx.Registers[i] = 0x0F;	// silent
	}
	s_ctx.NoiseShiftRegister = 0x8000;
	memcpy(s_given, s_ctx.Registers, sizeof(s_given));
	s_given_stereo = 0xFF;
	s_dc_in[0] = s_dc_in[1] = s_dc_out[0] = s_dc_out[1] = 0;
}

void SN76489_Init(int which, int PSGClockValue, int SamplingRate)
{
	(void) which;
	if (s_sng) {
		SNG_delete(s_sng);
	}
	s_sng = SNG_new((uint32_t) PSGClockValue, (uint32_t) SamplingRate);
	SNG_set_quality(s_sng, 1);		// its rate converter: the chip's clock, then our rate
	SNG_reset(s_sng);
	defaults();
	s_ctx.Clock = 0;
	s_ctx.dClock = (float) PSGClockValue / 16 / SamplingRate;
}

void SN76489_Reset(int which)
{
	(void) which;
	const float Clock = s_ctx.Clock, dClock = s_ctx.dClock;
	if (s_sng) {
		SNG_reset(s_sng);
	}
	defaults();
	s_ctx.Clock = Clock;
	s_ctx.dClock = dClock;
}

void SN76489_Shutdown(void)
{
	if (s_sng) {
		SNG_delete(s_sng);
		s_sng = NULL;
	}
}

void SN76489_Config(int which, int mute, int boost, int volume, int feedback)
{
	(void) which;
	s_ctx.Mute = mute;
	s_ctx.BoostNoise = boost;
	s_ctx.VolumeArray = volume;
	s_ctx.WhiteNoiseFeedback = feedback;	// emu76489 is always Sega's (FB_SEGAVDP)
}

void SN76489_SetContext(int which, uint8 *data)
{
	(void) which;
	memcpy(&s_ctx, data, sizeof(s_ctx));
}

void SN76489_GetContext(int which, uint8 *data)
{
	(void) which;
	memcpy(data, &s_ctx, sizeof(s_ctx));
}

uint8 *SN76489_GetContextPtr(int which)
{
	(void) which;
	return (uint8 *) &s_ctx;
}

int SN76489_GetContextSize(void)
{
	return sizeof(SN76489_Context);
}

void SN76489_Write(int which, int data)
{
	(void) which;
	// the registers as Maxim's context keeps them: latch and low bits, or a data byte
	if (data & 0x80) {
		const int r = (data >> 4) & 7;
		s_ctx.LatchedRegister = r;
		s_ctx.Registers[r] = (UINT16) ((s_ctx.Registers[r] & 0x3F0) | (data & 0x0F));
	} else {
		const int r = s_ctx.LatchedRegister;
		if (!(r & 1) && r < 5) {
			s_ctx.Registers[r] = (UINT16) ((s_ctx.Registers[r] & 0x0F) | ((data & 0x3F) << 4));
		} else {
			s_ctx.Registers[r] = (UINT16) (data & 0x0F);
		}
	}
	if (s_sng) {
		SNG_writeIO(s_sng, (uint32_t) data);
	}
	memcpy(s_given, s_ctx.Registers, sizeof(s_given));
}

void SN76489_GGStereoWrite(int which, int data)
{
	(void) which;
	s_ctx.PSGStereo = data;
	s_given_stereo = data;
	if (s_sng) {
		SNG_writeGGIO(s_sng, (uint32_t) data);
	}
}

// After a state load: the saved registers to emu76489 (the noise register restarts, as on a write)
static void give_back(void)
{
	for (int ch = 0; ch < 3; ch++) {
		const UINT16 period = s_ctx.Registers[2 * ch];
		SNG_writeIO(s_sng, 0x80 | (ch << 5) | (period & 0x0F));
		SNG_writeIO(s_sng, (period >> 4) & 0x3F);
		SNG_writeIO(s_sng, 0x90 | (ch << 5) | (s_ctx.Registers[2 * ch + 1] & 0x0F));
	}
	SNG_writeIO(s_sng, 0xE0 | (s_ctx.Registers[6] & 0x07));
	SNG_writeIO(s_sng, 0xF0 | (s_ctx.Registers[7] & 0x0F));
	SNG_writeGGIO(s_sng, (uint32_t) s_ctx.PSGStereo);
	memcpy(s_given, s_ctx.Registers, sizeof(s_given));
	s_given_stereo = s_ctx.PSGStereo;
}

void SN76489_Update(int which, INT16 **buffer, int length)
{
	(void) which;
	if (!s_sng) {
		return;
	}
	if (memcmp(s_given, s_ctx.Registers, sizeof(s_given)) != 0 || s_given_stereo != s_ctx.PSGStereo) {
		give_back();
	}
	for (int i = 0; i < length; i++) {
		int32_t out[2];
		SNG_calc_stereo(s_sng, out);
		for (int side = 0; side < 2; side++) {
			// y = x - x' + 0.995 y': the offset of the 0..4080 waves off (about 18 Hz at 22,050 Hz)
			const int32 x = out[side] * 437 / 1000;
			const int32 y = x - s_dc_in[side] + (s_dc_out[side] * 995) / 1000;
			s_dc_in[side] = x;
			s_dc_out[side] = y;
			buffer[side][i] = (INT16) (y > 32767 ? 32767 : y < -32768 ? -32768 : y);
		}
	}
}
