/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (c) 2026 David Crespo Tascón */
/*
 * The Master System's outer screen (emu_outer.h): its name, decoration, list, ABOUT and CONTROLS. Its keys as the guide's CONTROLS
 * (change both together).
 */
#include "emu_outer.h"
#include "../version.h"

static const char *const s_Exts[] = {".sms", 0};

static const emu_control_t s_Keyboard[] = {
	{"Arrows, W A S D", "the d-pad"}, {"Z, C, N", "button 2 (INVERT)"}, {"X, V, M", "button 1 (INVERT)"},
	{"Enter", "PAUSE"}, {"Esc, F12", "this menu"}, {"Esc held 2 s", "the launcher"}, {"F11", "the OSD"}, {0, 0}};
static const emu_control_t s_Pads[] = {
	{"D-pad, left stick", "the d-pad"}, {"South, West", "button 2 (INVERT)"}, {"East, North", "button 1 (INVERT)"},
	{"Start", "PAUSE"}, {"Home", "this menu"}, {"Select + Start held", "the launcher"}, {0, 0}};
static const emu_control_t s_Boot[] = {{"C, H, A", "composite, HDMI, auto"}, {0, 0}};
static const emu_controls_page_t s_Controls[] = {{"KEYBOARD", s_Keyboard}, {"PADS", s_Pads}, {"AT BOOT (TAP)", s_Boot}};

// MetalMaster: published on GitHub with a version
const emu_outer_t sms_outer = {
	"METALMASTER",
	{RMLOOK_DECO_VERTICAL, 3, {RMLOOK_RGB (0xE3, 0x06, 0x13), RMLOOK_RGB (0xF2, 0xF2, 0xF2), RMLOOK_RGB (0x6E, 0x6E, 0x6E)}},
	1, {{"GAMES", s_Exts, "SMS", "No games here."}},
	{"A Sega Master System emulator for the Raspberry Pi",
	 "Built on Circle (Rene Stange) and circle-stdlib (Stephan M\xFChlstrasser); SMS Plus (Charles MacDonald), z80emu (Lin "
	 "Ke-Fong), emu2413 and emu76489 (Mitsutaka Okazaki).",
	 "Put your games in the SMS/ folder. Master System is Sega's; not affiliated with Sega.", 0},
	3, s_Controls,
	"MetalMaster", METALMASTER_VERSION, "https://github.com/RetroMetalProject/metalmaster", 0, 0, 0, "metalmaster"};
