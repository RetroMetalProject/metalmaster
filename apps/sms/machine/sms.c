// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// RaspMetal: copied from the ESP32 version firmware/sms/main/sms.c at 018e441; changes marked
// "RaspMetal": the colours also as RGB (color_rgb), for HDMI.
/*
 * The Master System for components/emu_platform: retro-go's smsplus behind an emu_machine_t,
 * driven a frame at a time as retro-go's main_sms.c, its Z80 z80emu or z80cpp (main/z80_*.c).
 *
 * smsplus draws 256-pixel rows of bytes into the platform's framebuffer: a colour index in the low 5
 * bits and the priority and palette flags above, never above 0x7F. The CRAM's 32 colours (from 64)
 * arrive through render_copy_palette() when they change; every byte shows colour `byte & 31`, so a
 * changed colour rebuilds four bytes' entries (update_palette(), at a frame's start: at the field's).
 * The 192 (or 224) lines are drawn centred in the platform's 240.
 *
 * The pad: A (the right button) is the console's 2, B its 1, Start its Pause.
 *
 * FM: the menu's FM row (ON by default, as a Japanese console) gives the next game
 * loaded, or the next RESET, the YM2413 (main/fm.c); a game that looks for it then plays FM. Its samples
 * are mixed with the PSG's at SMS Plus GX's balance.
 *
 * Built with SMS_GG, the Game Gear: its own app ("gg", GG/, .gg), no FM.
 * A game in the Game Gear's mode shows its 160 x 144 window, which smsplus draws in 256-pixel lines; its
 * renderer hands each line to gg_line(), which copies the window centred (SIZE 1X) or scales it to
 * 240 x 216 (1.5X: of each two pixels the first drawn twice, of each two lines the first), black around.
 * A Game Gear game in the Master System's mode (smsplus's database: CONSOLE_GGMS) shows the Master
 * System's screen. Start is the Game Gear's Start.
 */
#include <stdio.h>
#include <string.h>
#include "esp_attr.h"
#include "esp_log.h"
#include "shared.h"
#include "emu_platform.h"
#include "emu_outer.h"
#include "fm.h"

static const char *TAG = "sms";
#if !SMS_GG
extern const emu_outer_t sms_outer;     // sms_outer.c
#endif

#if SMS_GG
static const char *const EXTS[] = { ".gg", NULL };
#else
static const char *const EXTS[] = { ".sms", NULL };
#endif

#define GG_W 160                        // the Game Gear's window
#define GG_H 144

static bool s_loaded;
static volatile uint8_t s_fm = !SMS_GG; // the menu's FM: the YM2413 from the next load or RESET
static volatile uint8_t s_size;         // the Game Gear's SIZE: 0 1X, 1 1.5X
static uint8_t *s_fb;                   // the platform's framebuffer, for gg_line()
static uint16_t s_pal565[256];          // render_copy_palette's: big-endian RGB565, the 32 repeated
static cvbsfb_yuv_t s_yuv[32];          // the colours the table holds
static uint32_t s_rgb[32];              // RaspMetal: the same colours as 0xRRGGBB
static int16_t s_mix[SOUND_HZ / 50 + 16];
static int s_mix_n;

uint32_t rg_crc32(uint32_t crc, const uint8_t *buf, size_t len)    // the shim's (rg_system.h)
{
    return emu_crc32(crc, buf, len);
}

static const char *palette_label(int palette)
{
    (void)palette;
    return "SMS";
}

static cvbsfb_yuv_t color(uint8_t v, int palette)
{
    (void)palette;
    return v < 0x80 ? s_yuv[v & 31] : (cvbsfb_yuv_t){0, 0, 0};    // smsplus's bytes stay below 0x80
}

// RaspMetal: the same as 0xRRGGBB, for HDMI
static uint32_t color_rgb(uint8_t v, int palette)
{
    (void)palette;
    return v < 0x80 ? s_rgb[v & 31] : 0;
}

// The CRAM's colours, if they changed since the last look: only the bytes showing a changed one are
// rebuilt (a fade changes all 32, 128 bytes; a colour cycle one or two)
static void update_palette(void)
{
    if (!render_copy_palette(s_pal565)) {
        return;
    }
    uint8_t bytes[128];
    int n = 0;
    for (int i = 0; i < 32; i++) {
        const uint16_t c = (uint16_t)((s_pal565[i] >> 8) | (s_pal565[i] << 8));   // to native RGB565
        const float r = ((c >> 11) & 31) / 31.0f, g = ((c >> 5) & 63) / 63.0f, b = (c & 31) / 31.0f;
        const float y = 0.299f * r + 0.587f * g + 0.114f * b;
        const cvbsfb_yuv_t yuv = {y, 0.493f * (b - y), 0.877f * (r - y)};
        // RaspMetal: RGB565 to 8 bits a channel (the 5 or 6 bits repeated in the low ones)
        const uint32_t r8 = ((c >> 11) & 31) << 3 | ((c >> 11) & 31) >> 2, g8 = ((c >> 5) & 63) << 2 | ((c >> 5) & 63) >> 4,
                       b8 = (c & 31) << 3 | (c & 31) >> 2;
        const uint32_t rgb = r8 << 16 | g8 << 8 | b8;
        if (memcmp(&yuv, &s_yuv[i], sizeof(yuv)) != 0 || rgb != s_rgb[i]) {
            s_yuv[i] = yuv;
            s_rgb[i] = rgb;
            for (int k = 0; k < 0x80; k += 32) {
                bytes[n++] = (uint8_t)(i + k);
            }
        }
    }
    if (n) {
        video_update_colors(bytes, n);
    }
}

// The lines centred in the platform's 240, for the height the last frame ended with. A game that
// switches from 192 to 240 lines mid-frame draws up to 24 rows below them: SMS_MACHINE.guard. Without
// it, Micro Machines and Fantastic Dizzy wrote over the heap (the sound timer's driver, a panic).
static void place_bitmap(void)
{
    const int h = bitmap.viewport.h > 0 && bitmap.viewport.h <= EMU_SCREEN_H ? bitmap.viewport.h : 192;
    bitmap.data = emu_framebuffer() + ((EMU_SCREEN_H - h) / 2) * EMU_SCREEN_W;
}

// The rows above and below the game's lines in its backdrop colour (VDP register 7), as a TV shows the
// border: smsplus draws only the game's lines, and our screens (the picker, the menu) leave theirs there
static void fill_border(void)
{
    const int h = bitmap.viewport.h > 0 && bitmap.viewport.h <= EMU_SCREEN_H ? bitmap.viewport.h : 192;
    const int top = (EMU_SCREEN_H - h) / 2;
    uint8_t *fb = emu_framebuffer();
    memset(fb, BACKDROP_COLOR, top * EMU_SCREEN_W);
    memset(fb + (top + h) * EMU_SCREEN_W, BACKDROP_COLOR, (EMU_SCREEN_H - top - h) * EMU_SCREEN_W);
}

static bool european(const char *name)  // a European release only: a 50 Hz console (no Game Gear is one)
{
    return !SMS_GG && strstr(name, "(Europe)") && !strstr(name, "USA") && !strstr(name, "World")
           && !strstr(name, "Japan") && !strstr(name, "Brazil");
}

// A Game Gear game in its own mode: the window, not the Master System's screen
static bool gg_window(void)
{
    return sms.console == CONSOLE_GG && bitmap.viewport.w == GG_W;
}

// smsplus's line hook (render.c): the window's line, from viewport.x in buf
static void IRAM_ATTR gg_line(int line, const uint8 *buf)
{
    if (line < 0 || line >= GG_H) {
        return;
    }
    const uint8_t *src = buf + bitmap.viewport.x;
    if (!s_size) {
        memcpy(s_fb + ((EMU_SCREEN_H - GG_H) / 2 + line) * EMU_SCREEN_W + (EMU_SCREEN_W - GG_W) / 2, src, GG_W);
        return;
    }
    const int y = (EMU_SCREEN_H - GG_H * 3 / 2) / 2 + line / 2 * 3 + (line & 1 ? 2 : 0);
    uint8_t *row = s_fb + y * EMU_SCREEN_W + (EMU_SCREEN_W - GG_W * 3 / 2) / 2, *d = row;
    for (int x = 0; x < GG_W; x += 2, d += 3) {
        d[0] = d[1] = src[x];
        d[2] = src[x + 1];
    }
    if (!(line & 1)) {
        memcpy(row + EMU_SCREEN_W, row, GG_W * 3 / 2);
    }
}

// Black around the window, at its SIZE: our screens (the picker, the menu) and the other SIZE leave theirs
static void fill_gg_border(void)
{
    const int w = s_size ? GG_W * 3 / 2 : GG_W, h = s_size ? GG_H * 3 / 2 : GG_H;
    const int x0 = (EMU_SCREEN_W - w) / 2, y0 = (EMU_SCREEN_H - h) / 2;
    memset(s_fb, C_BLACK, y0 * EMU_SCREEN_W);
    memset(s_fb + (y0 + h) * EMU_SCREEN_W, C_BLACK, (EMU_SCREEN_H - y0 - h) * EMU_SCREEN_W);
    for (int y = y0; y < y0 + h; y++) {
        memset(s_fb + y * EMU_SCREEN_W, C_BLACK, x0);
        memset(s_fb + y * EMU_SCREEN_W + x0 + w, C_BLACK, EMU_SCREEN_W - x0 - w);
    }
}

static esp_err_t load(const char *name, uint8_t *rom, size_t size)
{
    system_reset_config();
    option.sndrate = SOUND_HZ;
    option.overscan = 0;
    option.extra_gg = 0;
    option.console = 0;                 // from the header and the database
    option.country = european(name) ? 2 : 0;
    option.fm = s_fm ? SND_EMU2413 : SND_NONE;
    if (!load_rom(rom, size < 0x4000 ? 0x4000 : (int)size, (int)size)) {
        return ESP_ERR_INVALID_SIZE;
    }
    if (SMS_GG && !IS_GG) {
        sms.console = CONSOLE_GG;       // a Game Gear game without the header (a translated Columns)
    }
    s_fb = emu_framebuffer();
    bitmap.width = SMS_WIDTH;
    bitmap.height = SMS_HEIGHT;
    bitmap.pitch = EMU_SCREEN_W;
    bitmap.viewport.h = SMS_HEIGHT;
    place_bitmap();
    system_poweron();
    place_bitmap();
    update_palette();
    s_loaded = true;
    ESP_LOGI(TAG, "%s: console %d, %s, mapper %d, CRC %08lx, FM %s", name, sms.console,
             sms.display == DISPLAY_PAL ? "PAL" : "NTSC", cart.mapper, (unsigned long)cart.crc,
             sms.use_fm ? "on" : "off");
    return ESP_OK;
}

static void unload(void)
{
    system_shutdown();
    free(cart.sram);                    // load_rom's calloc
    cart.sram = NULL;
    s_loaded = false;
}

static bool pal(void)
{
    return s_loaded && sms.display == DISPLAY_PAL;
}

static int mapper(void)
{
    return s_loaded ? cart.mapper : -1;
}

static uint8_t pad_bits(uint8_t b)
{
    return (uint8_t)((b & EMU_PAD_UP ? INPUT_UP : 0) | (b & EMU_PAD_DOWN ? INPUT_DOWN : 0) |
                     (b & EMU_PAD_LEFT ? INPUT_LEFT : 0) | (b & EMU_PAD_RIGHT ? INPUT_RIGHT : 0) |
                     (b & EMU_PAD_B ? INPUT_BUTTON1 : 0) | (b & EMU_PAD_A ? INPUT_BUTTON2 : 0));
}

static void frame(const uint8_t pads[EMU_PADS])
{
    input.pad[0] = pad_bits(pads[0]);
    input.pad[1] = pad_bits(pads[1]);
    input.system = (pads[0] | pads[1]) & EMU_PAD_START ? (IS_GG ? INPUT_START : INPUT_PAUSE) : 0;
    update_palette();                   // the last frame's CRAM writes, while the field's first lines are blank
    const bool window = gg_window();
    render_line_hook = window ? gg_line : NULL;
    place_bitmap();
    system_frame(0);
    if (window) {
        fill_gg_border();
    } else {
        fill_border();
    }
    // stereo streams to one, as retro-go mixes them (x 2.75); the FM at SMS Plus GX's balance with them
    // (FM + PSG there, where retro-go raised the PSG alone), a frame late (fm.c)
    s_mix_n = snd.sample_count < (int)(sizeof(s_mix) / sizeof(s_mix[0])) ? snd.sample_count
                                                                      : (int)(sizeof(s_mix) / sizeof(s_mix[0]));
    // The frame before's. A game turns FM's output on with port 0xF2's bit 0; until then none is made
    const int16_t *fm = fm_running() ? fm_frame(snd.sample_count, sms.fm_detect & 1) : NULL;
    for (int i = 0; i < s_mix_n; i++) {
        int v = (int)((snd.stream[0][i] + snd.stream[1][i] + (fm ? 2 * fm[i] : 0)) * 1.375f);
        s_mix[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
}

static const int16_t *samples(int *n)
{
    *n = s_mix_n;
    return s_mix;
}

static void reset(void)
{
    // The menu's FM as it is now: the YM2413 made or dropped (sound_init) before the console restarts
    option.fm = s_fm ? SND_EMU2413 : SND_NONE;
    sms.use_fm = option.fm != SND_NONE;
    sound_init();
    system_reset();
}

static uint8_t *battery(size_t *len)
{
    // Every game's 32 KB: a game turns its RAM on only when it first saves (sms.save), after the load
    // that reads <game>.sav. A game without it never changes it, so nothing is written.
    *len = s_loaded && cart.sram ? 0x8000 : 0;
    return *len ? cart.sram : NULL;
}

// After smsplus's state, which holds no FM: "FM01" and the YM2413's registers, when it runs
static const char FM_TAG[4] = { 'F', 'M', '0', '1' };

extern size_t sms_state_bytes;                  // smsplus's state.c

static int state_write(void)
{
    sms_state_bytes = 0;
    system_save_state(NULL);
    if (fm_running()) {
        uint8_t regs[FM_REGS];
        fm_registers(regs);
        emu_state_out(FM_TAG, sizeof(FM_TAG));
        emu_state_out(regs, sizeof(regs));
    }
    return emu_state_out(NULL, 0) ? 0 : -1;     // whether all of it was written
}

static int state_read(size_t n)
{
    sms_state_bytes = 0;
    system_load_state(NULL);
    char tag[sizeof(FM_TAG)];
    uint8_t regs[FM_REGS];
    if (n >= sms_state_bytes + sizeof(tag) + sizeof(regs) && emu_state_in(tag, sizeof(tag)) && !memcmp(tag, FM_TAG, sizeof(tag)) &&
        emu_state_in(regs, sizeof(regs))) {
        fm_set_registers(regs);         // sound_init() made the YM2413 anew
    }
    update_palette();
    return n >= sms_state_bytes ? 0 : -1;
}

static void stat(char *out, size_t n)
{
    fm_stats_t st;
    fm_take_stats(&st);
    snprintf(out, n, "fm %d fm_avg_us %lu fm_max_us %lu fm_waits %lu fm_wait_max_us %lu fm_writes %lu fm_writes_max %lu"
             " fm_overflows %lu fm_peak %lu fm_detect 0x%02x fm_stack_free %lu", fm_running(), (unsigned long)st.avg_us,
             (unsigned long)st.max_us, (unsigned long)st.waits, (unsigned long)st.wait_max_us, (unsigned long)st.writes,
             (unsigned long)st.writes_max, (unsigned long)st.overflows, (unsigned long)st.peak, sms.fm_detect,
             (unsigned long)st.stack_free);
}

#if !SMS_GG
static const char *fm_label(int v)
{
    return v ? "ON" : "OFF";
}

static const char *fm_set(int v)
{
    s_fm = (uint8_t)v;
    // A game looks for FM when it starts: the change sounds after a RESET (or the next game)
    return s_loaded && (sms.use_fm != 0) != (v != 0) ? "APPLIES AT NEXT RESET" : NULL;
}
#else
static const char *size_label(int v)
{
    return v ? "1.5X" : "1X";
}

static const char *size_set(int v)
{
    s_size = (uint8_t)v;
    return NULL;
}
#endif

// RaspMetal: ASPECT RATIO TV: the console's 5.37 MHz pixel, 8:7 (composite's NATIVE the same 640 samples as before)
static void pixel_shape(int width, int *num, int *den)
{
    (void)width;
    *num = 8;
    *den = 7;
}

const emu_machine_t SMS_MACHINE = {
#if SMS_GG
    .id = "gg",
    .title = "GAME GEAR",
    .dir = "GG",
#else
    .id = "sms",
    .title = "MASTER SYSTEM",
    .dir = "SMS",
#endif
    .exts = EXTS,
#if !SMS_GG
    .ui = &emu_outer_ui,                // RaspMetal: every machine's own screens
    .outer = &sms_outer,
#endif
    .pitch = EMU_SCREEN_W,
    .overdraw = 0,
    .guard = (EMU_SCREEN_H - 192) / 2 * EMU_SCREEN_W,
    // The late video lines: 24 lines (1.5 ms) within 77 KB for the video, since a game takes about
    // 59 KB of internal RAM and with the 32 KB table a game's load at 16.667 MHz failed. At 3 samples a pixel
    // the 16 KB table: 24 lines at 11.25, 15 and 16.667 MHz, 20 at 13.75
    .ring_lines = 24,
    .video_heap_max = 77 * 1024,
    .sample_phase = 1,
    .palettes = 1,
    .default_palette = 0,
    .palette_label = palette_label,
    .color = color,
    .color_rgb = color_rgb,             // RaspMetal
    .pixel_shape = pixel_shape,         // RaspMetal
    .load = load,
    .unload = unload,
    .pal = pal,
    .mapper = mapper,
    .frame = frame,
    .samples = samples,
    .reset = reset,
    .battery = battery,
    .state_write = state_write,
    .state_read = state_read,
    .stat = stat,
#if SMS_GG
    .setting = "SIZE",                  // the default to be chosen on a CRT
    .settings = 2,
    .default_setting = 0,
    .setting_label = size_label,
    .setting_set = size_set,
#else
    .setting = "FM",
    .settings = 2,
    .default_setting = 1,
    .setting_label = fm_label,
    .setting_set = fm_set,
#endif
};
