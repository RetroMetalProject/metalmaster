// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// sms: the Sega Master System through retro-go's smsplus, on components/emu_platform. The
// machine is machine/sms.c, copied from the ESP32 version.
#include <circle/startup.h>

#include "emu_platform.h"

extern "C" const emu_machine_t SMS_MACHINE;

int main (void)
{
	if (emu_platform_run (&SMS_MACHINE) == 1)
	{
		reboot ();
		return EXIT_REBOOT;
	}
	halt ();
	return EXIT_HALT;
}
