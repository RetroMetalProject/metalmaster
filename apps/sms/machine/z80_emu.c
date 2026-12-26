// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// RaspMetal: copied unchanged from the ESP32 version firmware/sms/main/ at 018e441.
/*
 * smsplus's CPU interface (cpu/z80.h) over z80emu (Lin Ke-Fong, "free, do whatever you want").
 *
 * z80emu keeps its registers in a Z80_STATE; smsplus reads and writes Z80's fields (states, reset), so
 * they are copied into the Z80_STATE before each run and back after it. smsplus calls z80_execute()
 * about once a line (228 cycles), so the copies cost little.
 *
 * Interrupts, as smsplus's old core took them (an IRQ line checked before every instruction):
 * - the IRQ is a level: it is taken before a run, and after the instruction that follows an EI, which
 *   z80emu stops on (Z80_CATCH_EI, third_party/z80emu/z80config.h);
 * - the NMI (the console's Pause) is an edge, taken before the next run;
 * - HALT stops z80emu (Z80_CATCH_HALT) with PC past it; the CPU stays halted, its cycles spent idle,
 *   until an interrupt is taken.
 */
#include <string.h>
#include "esp_attr.h"
#include "cpu/z80.h"
#include "z80emu.h"
#include "cvbs_fb.h"                    // cvbsfb_debug_tag

Z80_Regs Z80;
int z80_cycle_count;
unsigned char *cpu_readmap[64];
unsigned char *cpu_writemap[64];

static Z80_STATE s_cpu;

static void to_core(void)
{
    s_cpu.registers.word[Z80_AF] = Z80.af.w.l;
    s_cpu.registers.word[Z80_BC] = Z80.bc.w.l;
    s_cpu.registers.word[Z80_DE] = Z80.de.w.l;
    s_cpu.registers.word[Z80_HL] = Z80.hl.w.l;
    s_cpu.registers.word[Z80_IX] = Z80.ix.w.l;
    s_cpu.registers.word[Z80_IY] = Z80.iy.w.l;
    s_cpu.registers.word[Z80_SP] = Z80.sp.w.l;
    s_cpu.alternates[Z80_BC] = Z80.bc2.w.l;
    s_cpu.alternates[Z80_DE] = Z80.de2.w.l;
    s_cpu.alternates[Z80_HL] = Z80.hl2.w.l;
    s_cpu.alternates[Z80_AF] = Z80.af2.w.l;
    s_cpu.pc = Z80.pc.w.l;
    s_cpu.i = Z80.i;
    s_cpu.r = (Z80.r & 0x7f) | (Z80.r2 & 0x80);
    s_cpu.iff1 = Z80.iff1;
    s_cpu.iff2 = Z80.iff2;
    s_cpu.im = Z80.im;
}

static void from_core(void)
{
    Z80.af.d = s_cpu.registers.word[Z80_AF];
    Z80.bc.d = s_cpu.registers.word[Z80_BC];
    Z80.de.d = s_cpu.registers.word[Z80_DE];
    Z80.hl.d = s_cpu.registers.word[Z80_HL];
    Z80.ix.d = s_cpu.registers.word[Z80_IX];
    Z80.iy.d = s_cpu.registers.word[Z80_IY];
    Z80.sp.d = s_cpu.registers.word[Z80_SP];
    Z80.bc2.d = s_cpu.alternates[Z80_BC];
    Z80.de2.d = s_cpu.alternates[Z80_DE];
    Z80.hl2.d = s_cpu.alternates[Z80_HL];
    Z80.af2.d = s_cpu.alternates[Z80_AF];
    Z80.pc.d = s_cpu.pc & 0xffff;
    Z80.i = (uint8_t)s_cpu.i;
    Z80.r = s_cpu.r & 0x7f;
    Z80.r2 = s_cpu.r & 0x80;
    Z80.iff1 = (uint8_t)s_cpu.iff1;
    Z80.iff2 = (uint8_t)s_cpu.iff2;
    Z80.im = (uint8_t)s_cpu.im;
}

void z80_init(int index, int clock, const void *config, int (*irq_callback)(int))
{
    (void)index;
    (void)clock;
    (void)config;
    memset(&Z80, 0, sizeof(Z80));
    Z80.irq_callback = irq_callback;
    Z80Reset(&s_cpu);
    from_core();
}

void z80_reset(void)
{
    Z80Reset(&s_cpu);
    from_core();
    Z80.halt = 0;
    Z80.after_ei = 0;
    Z80.nmi_pending = 0;
    Z80.wz.d = 0;
}

static int take_interrupts(void)          // cycles spent accepting one, if one was taken
{
    int cycles = 0;
    if (Z80.nmi_pending) {
        Z80.nmi_pending = 0;
        Z80.halt = 0;
        cycles += Z80NonMaskableInterrupt(&s_cpu, NULL);
    }
    if (Z80.irq_state != CLEAR_LINE && s_cpu.iff1 && !Z80.after_ei) {
        const int c = Z80Interrupt(&s_cpu, 0xff, NULL);     // mode 1 on the SMS: RST 38h
        if (c) {
            Z80.halt = 0;
            if (Z80.irq_callback) {
                Z80.irq_callback(0);
            }
        }
        cycles += c;
    }
    Z80.after_ei = 0;
    return cycles;
}

IRAM_ATTR int z80_execute(int cycles)
{
    int done = 0;
    cvbsfb_debug_tag = 10u | (uint32_t)Z80.pc.w.l << 16;    // cvbs_fb's catch-up log: the Z80, at this PC
    to_core();
    while (done < cycles) {
        done += take_interrupts();
        if (Z80.halt) {                 // halted: nothing but the wait for an interrupt
            done = cycles > done ? cycles : done;
            break;
        }
        done += Z80Emulate(&s_cpu, cycles - done, NULL);
        if (s_cpu.status == Z80_STATUS_HALT) {
            Z80.halt = 1;
        } else if (s_cpu.status == Z80_STATUS_EI) {
            // no interrupt before the next instruction: run exactly it, then look again
            Z80.after_ei = 1;
            done += Z80Emulate(&s_cpu, 0, NULL);
            Z80.after_ei = 0;
            if (s_cpu.status == Z80_STATUS_HALT) {
                Z80.halt = 1;
            }
        }
    }
    from_core();
    z80_cycle_count += done;
    cvbsfb_debug_tag = 1;                // back in the machine's frame
    return done;
}

void z80_set_irq_line(int irqline, int state)
{
    if (irqline == INPUT_LINE_NMI) {
        if (Z80.nmi_state == CLEAR_LINE && state != CLEAR_LINE) {
            Z80.nmi_pending = 1;        // on the rising edge
        }
        Z80.nmi_state = (uint8_t)state;
    } else {
        Z80.irq_state = (uint8_t)state;
    }
}

void z80_reset_cycle_count(void)
{
    z80_cycle_count = 0;
}

int z80_get_elapsed_cycles(void)
{
    return z80_cycle_count;
}
