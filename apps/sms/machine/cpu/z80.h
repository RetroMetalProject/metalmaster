// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// RaspMetal: copied unchanged from the ESP32 version firmware/sms/main/ at 018e441.
/*
 * smsplus's CPU interface: what its files use from a Z80 core, written anew for the Z80s that
 * replace MAME's (whose z80.h, z80.c and cpuintrf.h are not imported: "freeware for non-commercial
 * purposes"). smsplus includes it as "cpu/z80.h"; main/z80_emu.c implements it over z80emu,
 * main/z80_cpp.c over z80cpp (CMake's SMS_Z80).
 *
 * The registers live in Z80 between calls, so that smsplus's state.c can save and load them field by
 * field. Memory: cpu_readmap's 64 pages of 1 KB are read straight; writes go through Z80.mem_write (the
 * mappers); ports through Z80.port_read and Z80.port_write.
 */
#pragma once

#include <stdint.h>

/* The integer types smsplus's files take from MAME's CPU headers (sn76489.h uses them). The same
 * types as ym2413.h, which declares them again */
#ifndef OSD_CPU_H                       /* ym2413.h's guard for them */
#define OSD_CPU_H
typedef unsigned char   UINT8;
typedef unsigned short  UINT16;
typedef unsigned int    UINT32;
typedef signed char     INT8;
typedef signed short    INT16;
typedef signed int      INT32;
#endif

#define CLEAR_LINE      0
#define ASSERT_LINE     1
#define INPUT_LINE_IRQ0 0               // z80_set_irq_line's line for the IRQ (the VDP's)
#define INPUT_LINE_NMI  32              // and for the NMI (the console's Pause)

typedef union {                         // little-endian, as the ESP32
    struct { uint8_t l, h, h2, h3; } b;
    struct { uint16_t l, h; } w;
    uint32_t d;
} PAIR;

typedef struct {
    PAIR pc, sp, af, bc, de, hl, ix, iy, wz;
    PAIR af2, bc2, de2, hl2;
    uint8_t r, r2;                      // R's low 7 bits in r, bit 7 in r2
    uint8_t iff1, iff2;
    uint8_t halt, im, i;
    uint8_t nmi_state, nmi_pending, irq_state, after_ei;
    int (*irq_callback)(int irqline);
    uint8_t (*mem_read)(uint16_t address);
    void (*mem_write)(uint16_t address, uint8_t data);
    void (*port_write)(uint16_t port, uint8_t data);
    uint8_t (*port_read)(uint16_t port);
} Z80_Regs;

extern Z80_Regs Z80;
extern int z80_cycle_count;             // cycles run since z80_reset_cycle_count(), at the last return
extern unsigned char *cpu_readmap[64];
extern unsigned char *cpu_writemap[64];

void z80_init(int index, int clock, const void *config, int (*irq_callback)(int));
void z80_reset(void);                   // the registers; the callbacks stay
int z80_execute(int cycles);            // at least `cycles` cycles; returns those run
void z80_set_irq_line(int irqline, int state);   // 0: the IRQ (level), INPUT_LINE_NMI: the NMI (edge)
void z80_reset_cycle_count(void);
int z80_get_elapsed_cycles(void);
