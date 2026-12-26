// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// RaspMetal: copied unchanged from the ESP32 version firmware/sms/main/ at 018e441.
// The part of retro-go's rg_system.h that smsplus uses when built with RETRO_GO (shared.h): its log
// macro and a CRC-32 for the game database (as the NES's). esp_attr.h too:
// smsplus marks code IRAM_ATTR, which it defines only without RETRO_GO.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "esp_attr.h"

#define RG_LOG_PRINTF 0
#define rg_system_log(level, context, ...) printf(__VA_ARGS__)

// zlib's CRC-32 (the CRCs in smsplus's loadrom.c database); sms.c, through emu_platform's emu_crc32
uint32_t rg_crc32(uint32_t crc, const uint8_t *buf, size_t len);
