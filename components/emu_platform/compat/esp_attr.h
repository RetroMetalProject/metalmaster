// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// Stand-in for ESP-IDF's esp_attr.h: on the Pi, code and data need no special placement
#ifndef RM_COMPAT_ESP_ATTR_H
#define RM_COMPAT_ESP_ATTR_H
#define IRAM_ATTR
#define DRAM_ATTR
#define EXT_RAM_BSS_ATTR
#endif
