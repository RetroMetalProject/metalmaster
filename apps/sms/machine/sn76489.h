// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * The SN76489 interface smsplus's sound.c and state.c call, for the PSG through Mitsutaka Okazaki's
 * emu76489 (third_party/emu76489, MIT) in psg.c: RaspMetal's, in place of smsplus's
 * sound/sn76489.c and .h, which state no licence.
 *
 * SN76489_Context keeps the field layout of the context smsplus's save states hold (92 bytes on the
 * ESP32 and here), so states move between the machines; its registers are what matters, and psg.c
 * hands them to emu76489 again after a state is loaded.
 */
#ifndef _SN76489_H_
#define _SN76489_H_

#define MAX_SN76489     1

enum feedback_patterns {
    FB_BBCMICRO =   0x8005, /* the original TI chip */
    FB_SC3000   =   0x0006, /* the SC-3000's: not emulated by emu76489, which is Sega's */
    FB_SEGAVDP  =   0x0009, /* Sega's VDP: the Master System and the Game Gear */
};

enum volume_modes { VOL_TRUNC = 0, VOL_FULL = 1 };
enum boost_modes { BOOST_OFF = 0, BOOST_ON = 1 };
enum mute_values {
    MUTE_ALLOFF = 0, MUTE_TONE1 = 1, MUTE_TONE2 = 2, MUTE_TONE3 = 4, MUTE_NOISE = 8, MUTE_ALLON = 15,
};

typedef struct
{
    int Mute;
    int BoostNoise;
    int VolumeArray;
    float Clock;
    float dClock;
    int PSGStereo;
    int NumClocksForSample;
    int WhiteNoiseFeedback;
    UINT16 Registers[8];        /* tone, volume x 4: what emu76489 is given back after a state load */
    int LatchedRegister;
    UINT16 NoiseShiftRegister;
    INT16 NoiseFreq;
    INT16 ToneFreqVals[4];
    INT8 ToneFreqPos[4];
    INT16 Channels[4];
    INT32 IntermediatePos[4];
} SN76489_Context;

void SN76489_Init(int which, int PSGClockValue, int SamplingRate);
void SN76489_Reset(int which);
void SN76489_Shutdown(void);
void SN76489_Config(int which, int mute, int boost, int volume, int feedback);
void SN76489_SetContext(int which, uint8 *data);
void SN76489_GetContext(int which, uint8 *data);
uint8 *SN76489_GetContextPtr(int which);
int SN76489_GetContextSize(void);
void SN76489_Write(int which, int data);
void SN76489_GGStereoWrite(int which, int data);
void SN76489_Update(int which, INT16 **buffer, int length);

#endif
