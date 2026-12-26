// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// RaspMetal: copied unchanged from the ESP32 version firmware/sms/main/ at 018e441.
// The Master System's FM (the YM2413) through emu2413 on core 0, for smsplus's sound.c (fm.c)
#ifndef SMS_FM_H
#define SMS_FM_H

#include <stdbool.h>
#include <stdint.h>

#define FM_REGS 0x40

void fm_init(uint32_t clock, int rate);  // sound_init(), when the game has FM (option.fm)
void fm_shutdown(void);
void fm_reset(void);
void fm_write(int offset, int data);     // ports 0xF0 (0: the register) and 0xF1 (1: its value)
void fm_update(int pos, int n);          // the frame's samples counted up to pos + n
bool fm_running(void);
const int16_t *fm_frame(int n, bool heard);  // once a frame, after it: the frame before's n samples;
                                         // !heard: FM's output off, its registers kept, nothing made
void fm_registers(uint8_t regs[FM_REGS]);        // the registers written, for a save state
void fm_set_registers(const uint8_t regs[FM_REGS]);

typedef struct {
    uint32_t avg_us, max_us;             // core 0's synthesis of a frame
    uint32_t waits, wait_max_us;         // frames whose end waited for the frame before's synthesis
    uint32_t writes, writes_max;         // register writes, and the most in a frame
    uint32_t overflows;                  // writes dropped from a full log
    uint32_t peak;                       // the samples' largest magnitude
    uint32_t stack_free;                 // the task's stack never used
} fm_stats_t;
void fm_take_stats(fm_stats_t *st);      // since the last

#endif
