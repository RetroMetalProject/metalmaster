// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// RaspMetal: copied unchanged from the ESP32 version firmware/sms/main/ at 018e441.
// In smsplus's place: its coleco_bios.h is the ColecoVision's BIOS, Coleco's ROM, and is not
// imported. loadrom.c points at it only for option.console 6 (ColecoVision), which this firmware never
// sets, so ColecoVision games do not run.
#pragma once

static const unsigned char ColecoVision_BIOS[1] = { 0xFF };
