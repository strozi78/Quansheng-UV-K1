/* Copyright 2026 Kriss80 Elektryczny SP6HAX
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */

/*
 * Modified for CB-Radio on F4HWN v7.0.0 Fusion.
 * Adds the extended channel plan, USB reception, a settings menu and CH 9.
 */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "app_api.h"

#ifndef APP_VERSION
#define APP_VERSION "dev"     /* build.sh passes the release version */
#endif
#define SIGNATURE "v" APP_VERSION " S56ZMS"

/* ---- receiver registers ---- */
enum {
    BK_CTRL    = 0x30,
    BK_DEMOD   = 0x31,          /* bit 0: AM demodulation (UV-K1)      */
    BK_GPIO    = 0x33,
    BK_FREQ_L  = 0x38,
    BK_FREQ_H  = 0x39,
    BK_AFC     = 0x73,          /* bit 4: AFC disabled                 */
};
#define LNA_UHF        0x08u
#define LNA_VHF        0x04u

/* ---- parameters ---- */
#define CHANNELS       40u
#define CHANNEL_9       8u
#define CHANNEL_19     18u      /* zero-based index */
#define CENTER_BAND     4u
#define BANDS           9u
#define ALL_CHANNELS    (BANDS * CHANNELS)
#define BAND_KHZ        450
#define RX_LINK_ONLY    0xBFF1u   /* BK4819 normal RX, TX DSP, microphone and PA gain off */
#define AF_USB          5u        /* BK4819_AF_BASEBAND2 in Fusion v7 */
#define DWELL_MS       150u     /* time per channel while scanning     */
#define RESUME_MS      2000u    /* silence after a signal before scanning on */
#define SETTLE_MS      40u      /* PLL and RSSI after retuning         */
#define SQ_MIN         2        /* squelch: dB above the measured noise floor */
#define SQ_MAX         40
#define SQ_DEFAULT     10
#define SQ_STEP        2
#define SQ_HYSTERESIS  3
#define BAR_MIN        (-126)   /* signal bar: -126 .. -50 dBm         */
#define BAR_END        104      /* last bar pixel; "(1-7)" follows it  */
#define OPEN_SAMPLES   4        /* 40 ms above the threshold to open   */
#define CLOSE_SAMPLES  15       /* 150 ms below it to close            */
#define CFG_MAGIC      0x5A
#define NONE           0xFFu

enum state { IDLE, RECEIVING, WAITING };
enum modulation { FM, AM, USB };
enum { NO_MENU, MODULATION_MENU, SCAN_MENU };

/* Saved settings: exactly this order, byte by byte. */
typedef struct {
    uint8_t magic;
    uint8_t channel;
    uint8_t band, mode, flags; /* flags: extended plan and 0 raster */
    int8_t  sq;                 /* dB above the noise floor            */
    uint8_t skipped[5];         /* 40 bits, a set bit = skipped channel */
} settings_t;

#define FLAG_ALL    0x01u
#define FLAG_ZERO   0x02u

struct scanner {
    settings_t cfg;
    uint8_t state, last, lastBand, key, menu;
    uint8_t extraSkipped[BANDS - 1u][5];
    bool scan, monitor, running, redraw, audio;
    uint8_t count;              /* samples in a row past the threshold */
    int16_t rssi;               /* averaged, dBm                       */
    int32_t rssiQ4;             /* running average, dBm x 16           */
    int32_t floorQ4;            /* noise floor, dBm x 16               */
    bool floorSet;
    uint32_t tunedAt, signalAt, pressedAt, drawnAt;
    const app_api_t *api;
};

#define API (scan->api)

/* ---- channel plan ---- */

static uint32_t channelKhz(struct scanner *scan, uint8_t band, uint8_t ch)
{
    /* swapped channels 23-25: 27.255 / 27.235 / 27.245 */
    if (ch == 22u)                   ch = 24u;
    else if (ch == 23u || ch == 24u) ch = (uint8_t)(ch - 1u);

    uint32_t f = 26965u + 10u * ch;
    f += 10u * ((ch >= 3u) + (ch >= 7u) + (ch >= 11u) + (ch >= 15u) + (ch >= 19u));
    const int32_t offset = ((int32_t)band - CENTER_BAND) * BAND_KHZ;
    return (uint32_t)((int32_t)f + offset - ((scan->cfg.flags & FLAG_ZERO) ? 5 : 0));
}

static uint8_t *skipBits(struct scanner *scan, uint8_t band)
{
    if (band == CENTER_BAND)
        return scan->cfg.skipped;
    return scan->extraSkipped[band - (band > CENTER_BAND)];
}

static bool isSkipped(struct scanner *scan, uint8_t band, uint8_t ch)
{
    return (skipBits(scan, band)[ch >> 3] >> (ch & 7u)) & 1u;
}

/* ---- radio ---- */

/* Speaker on/off: the amplifier and the receiver's AF output together. */
static void setAudio(struct scanner *scan, bool on)
{
    if (on == scan->audio)
        return;
    scan->audio = on;
    const uint8_t mode = scan->cfg.mode == USB ? AF_USB : APP_AF_FM;
    API->set_af(on ? mode : APP_AF_MUTE);
    API->audio_path(on);
}

static void tune(struct scanner *scan)
{
    const uint32_t f = channelKhz(scan, scan->cfg.band, scan->cfg.channel) * 100u;   /* 10 Hz units */
    void (*const write)(uint8_t, uint16_t) = API->bk_write;

    write(BK_FREQ_L, (uint16_t)f);
    write(BK_FREQ_H, (uint16_t)(f >> 16));
    write(BK_CTRL, 0);
    write(BK_CTRL, RX_LINK_ONLY);
    setAudio(scan, scan->monitor);
    scan->tunedAt = API->ticks_ms();
    scan->state = IDLE;
    scan->redraw = true;
}

static void setModulation(struct scanner *scan)
{
    void (*const write)(uint8_t, uint16_t) = API->bk_write;
    const uint16_t demod = API->bk_read(BK_DEMOD);
    const uint16_t afc = API->bk_read(BK_AFC);

    setAudio(scan, false);
    write(0x3D, scan->cfg.mode == USB ? 0u : 0x2AABu);
    write(BK_DEMOD, demod & ~3u); /* clear AM and prior VFO scrambler */
    if (scan->cfg.mode == AM) {
        write(BK_DEMOD, (demod & ~3u) | 1u);
        write(0x42, 0x6f5c);
        write(0x2a, 0x7434);
        write(BK_AFC, afc | 0x10u);
    } else {
        write(0x42, 0x6b5a);
        write(0x2a, 0x7400);
        write(0x2b, 0x0000);
        write(0x2f, 0x9890);
        write(BK_AFC, scan->cfg.mode == USB ? afc | 0x10u : afc & ~0x10u);
    }
}

static void selectVhfPath(struct scanner *scan)
{
    const uint16_t gpio = API->bk_read(BK_GPIO);
    API->bk_write(BK_GPIO, (uint16_t)((gpio & ~LNA_UHF) | LNA_VHF));
}

/* Next channel in direction dir; the scan skips the skip list (unless it holds them all). */
static void move(struct scanner *scan, int8_t dir, bool skip)
{
    uint8_t ch = scan->cfg.channel;
    uint8_t band = scan->cfg.band;
    const bool all = (scan->cfg.flags & FLAG_ALL) != 0;
    const uint16_t count = all ? ALL_CHANNELS : CHANNELS;
    for (uint16_t i = 0; i < count; ++i) {
        if (dir > 0) {
            if (++ch == CHANNELS) {
                ch = 0;
                if (all && ++band == BANDS)
                    band = 0;
            }
        } else if (ch == 0) {
            ch = CHANNELS - 1u;
            if (all)
                band = band ? band - 1u : BANDS - 1u;
        } else {
            --ch;
        }
        if (!skip || !isSkipped(scan, band, ch))
            break;
    }
    scan->cfg.channel = ch;
    scan->cfg.band = band;
    tune(scan);
}

/* ---- squelch and scanner ---- */

/* Squelch relative to the noise: the floor follows the averaged RSSI down
 * quickly and up slowly (~1.3 s) while nothing is received, and the speaker
 * opens sq dB above it. The averaged RSSI has to stay past the threshold for
 * several samples: single noise spikes on 27 MHz must not open it. */
static int16_t threshold(struct scanner *scan)
{
    return (int16_t)((scan->floorQ4 >> 4) + scan->cfg.sq);
}

static void track(struct scanner *scan, uint32_t now)
{
    const int32_t raw = API->rssi_dbm();
    if (now - scan->tunedAt < SETTLE_MS) {
        scan->rssiQ4 = raw * 16;
        scan->rssi = (int16_t)raw;
        scan->count = 0;
        return;
    }
    scan->rssiQ4 += (raw * 16 - scan->rssiQ4) >> 2;
    scan->rssi = (int16_t)(scan->rssiQ4 >> 4);

    if (!scan->floorSet) {
        scan->floorQ4 = scan->rssiQ4;
        scan->floorSet = true;
    } else if (scan->state != RECEIVING && scan->count == 0) {
        const int32_t d = scan->rssiQ4 - scan->floorQ4;
        scan->floorQ4 += d < 0 ? d >> 2 : d >> 7;
    }

    const uint8_t previous = scan->state;
    if (scan->state == RECEIVING) {
        if (scan->rssi >= threshold(scan) - SQ_HYSTERESIS) {
            scan->count = 0;
            scan->signalAt = now;
        } else if (++scan->count >= CLOSE_SAMPLES) {
            scan->count = 0;
            scan->state = WAITING;
        }
    } else if (scan->rssi >= threshold(scan)) {
        if (++scan->count >= OPEN_SAMPLES) {
            scan->count = 0;
            scan->state = RECEIVING;
            scan->signalAt = now;
            scan->last = scan->cfg.channel;
            scan->lastBand = scan->cfg.band;
        }
    } else {
        scan->count = 0;
        if (scan->state == WAITING && now - scan->signalAt >= RESUME_MS)
            scan->state = IDLE;
    }

    setAudio(scan, scan->state == RECEIVING || scan->monitor);
    if (scan->state != previous)
        scan->redraw = true;

    if (scan->scan && !scan->menu && !scan->monitor && scan->state == IDLE && scan->count == 0 &&
        now - scan->tunedAt >= DWELL_MS)
        move(scan, +1, true);
}

/* ---- display ---- */

static char *putText(char *o, const char *t){ while (*t) *o++ = *t++; return o; }

__attribute__((noinline))
static char *putNumber(struct scanner *scan, char *o, int32_t v){ return API->append_i32(o, v); }

static char *putChannel(struct scanner *scan, char *o, uint8_t ch)
{
    if (ch < 9u)
        *o++ = '0';
    return putNumber(scan, o, ch + 1);
}

static int32_t toPixel(int32_t dbm)
{
    int32_t x = (dbm - BAR_MIN) * 11 / 8;            /* -126..-50 dBm -> 0..104 px */
    return x < 0 ? 0 : x > BAR_END ? BAR_END : x;
}

static void draw(struct scanner *scan)
{
    static const char stateText[][5] = {"", "RX", "WAIT"};
    static const char modes[][4] = {"FM", "AM", "USB"};
    char b[28], *o;
    uint8_t (*const screen)[128] = API->fb;

    API->display_clear();
    API->status_clear();
    API->draw_battery();
    if (scan->menu) {
        API->print_bold("CB SCAN MENU", 0, 0, 0);
        o = putText(b, scan->menu == MODULATION_MENU ? "> Mode: " : "  Mode: ");
        *putText(o, modes[scan->cfg.mode]) = '\0';
        API->print_normal(b, 4, 0, 2);
        o = putText(b, scan->menu == SCAN_MENU ? "> Scan: " : "  Scan: ");
        *putText(o, (scan->cfg.flags & FLAG_ALL) ? "ALL CB" : "CB") = '\0';
        API->print_normal(b, 4, 0, 4);
        API->print_tiny("MENU: Change  EXIT: Back", 2, 49, false, true);
        for (uint8_t page = 0; page < 8; ++page)
            API->blit_page(page);
        scan->redraw = false;
        return;
    }
    /* key hints: "(*)" starts the scan, "(3)" switches the raster; the scan
     * label is highlighted while scanning */
    if (scan->scan)
        API->print_inverse("SCAN (*)", 2, 0, true, true, 34);
    else
        API->print_tiny("SCAN (*)", 2, 1, true, true);
    o = putText(b, scan->monitor ? "MON " : "");
    *putText(o, stateText[scan->state]) = '\0';
    API->print_tiny(b, 38, 1, true, true);

    API->print_bold("CB SCAN", 0, 0, 0);
    API->print_normal(modes[scan->cfg.mode], 59, 0, 0);
    API->print_tiny((scan->cfg.flags & FLAG_ZERO) ? "0 (3)" : "5 (3)", 105, 1, false, true);

    o = putChannel(scan, putText(b, "CH "), scan->cfg.channel);
    if (scan->cfg.band != CENTER_BAND) {
        const int8_t delta = (int8_t)scan->cfg.band - CENTER_BAND;
        o = putNumber(scan, putText(o, " "), delta < 0 ? -delta : delta);
        o = putText(o, delta < 0 ? "x DOWN" : "x UP");
    }
    *o = '\0';
    API->print_bold(b, 0, 127, 2);
    if (isSkipped(scan, scan->cfg.band, scan->cfg.channel))
        API->print_tiny("SKIP", 108, 11, false, true);

    API->draw_frequency(channelKhz(scan, scan->cfg.band, scan->cfg.channel) * 100u, 16, 3);

    /* signal bar on line 5, the vertical mark is the squelch threshold */
    const int32_t len = toPixel(scan->rssi);
    for (int32_t x = 0; x < len; x++)
        screen[5][x] = 0x18;
    screen[5][toPixel(threshold(scan))] = 0x7E;
    API->print_tiny("(1-7)", 108, 41, false, true);     /* squelch keys */

    o = putNumber(scan, b, scan->rssi);
    o = putText(o, " N");
    o = putNumber(scan, o, scan->floorQ4 >> 4);
    o = putText(o, " SQ+");
    o = putNumber(scan, o, scan->cfg.sq);
    if (scan->last != NONE)
        o = putChannel(scan, putText(o, " L"), scan->last);
    *o = '\0';
    /* the 3x5 font is 6 rows tall: from y = 49 it stays inside line 6 */
    API->print_tiny(b, 0, 49, false, true);
    /* version and callsign, right-aligned: 4 px per character */
    API->print_tiny(SIGNATURE, (uint8_t)(128u - 4u * (sizeof SIGNATURE - 1u)), 49, false, true);

    for (uint8_t page = 0; page < 8; ++page)
        API->blit_page(page);
    scan->redraw = false;
}

/* ---- keys ---- */

static void onKey(struct scanner *scan, uint8_t key)
{
    if (scan->menu) {
        if (key == APP_KEY_EXIT)
            scan->menu = NO_MENU;
        else if (key == APP_KEY_UP || key == APP_KEY_DOWN)
            scan->menu = scan->menu == MODULATION_MENU ? SCAN_MENU : MODULATION_MENU;
        else if (key == APP_KEY_MENU) {
            if (scan->menu == MODULATION_MENU) {
                scan->cfg.mode = scan->cfg.mode == USB ? FM : scan->cfg.mode + 1u;
                scan->floorSet = false;
                setModulation(scan);
                tune(scan);
            } else {
                scan->cfg.flags ^= FLAG_ALL;
                if (!(scan->cfg.flags & FLAG_ALL) && scan->cfg.band != CENTER_BAND) {
                    scan->cfg.band = CENTER_BAND;
                    tune(scan);
                }
            }
        }
        scan->redraw = true;
        return;
    }

    switch (key) {
    case APP_KEY_UP:
    case APP_KEY_DOWN:
        scan->scan = false;
        move(scan, API->nav_dir(key), false);
        break;
    case APP_KEY_STAR:
        scan->scan = !scan->scan;
        break;
    case APP_KEY_MENU:
        scan->menu = MODULATION_MENU;
        break;
    case APP_KEY_1:
        if (scan->cfg.sq > SQ_MIN) scan->cfg.sq = (int8_t)(scan->cfg.sq - SQ_STEP);
        break;
    case APP_KEY_7:
        if (scan->cfg.sq < SQ_MAX) scan->cfg.sq = (int8_t)(scan->cfg.sq + SQ_STEP);
        break;
    case APP_KEY_3:
        scan->cfg.flags ^= FLAG_ZERO;
        tune(scan);
        break;
    case APP_KEY_5:
        skipBits(scan, scan->cfg.band)[scan->cfg.channel >> 3] ^= (uint8_t)(1u << (scan->cfg.channel & 7u));
        break;
    case APP_KEY_8:
        if (scan->last != NONE && (scan->lastBand == CENTER_BAND || (scan->cfg.flags & FLAG_ALL))) {
            scan->scan = false;
            scan->cfg.channel = scan->last;
            scan->cfg.band = scan->lastBand;
            tune(scan);
        }
        break;
    case APP_KEY_9:
        scan->scan = false;
        scan->cfg.band = CENTER_BAND;
        scan->cfg.channel = CHANNEL_9;
        scan->cfg.flags &= ~FLAG_ZERO;
        tune(scan);
        break;
    case APP_KEY_0:
        scan->monitor = !scan->monitor;
        break;
    case APP_KEY_EXIT:
        scan->running = false;
        break;
    default:
        return;                 /* PTT and the rest: nothing, the app never transmits */
    }
    scan->redraw = true;
}

static void pollKeys(struct scanner *scan, uint32_t now)
{
    const uint8_t k = API->get_key();

    if (k == APP_KEY_SAVER)
        return;
    if (k == APP_KEY_WAKE) {
        scan->redraw = true;
        return;
    }
    if (k == APP_KEY_INVALID) {
        scan->key = APP_KEY_INVALID;
        return;
    }
    if (k != scan->key) {
        scan->key = k;
        scan->pressedAt = now;
        API->backlight_on();
        onKey(scan, k);
    } else if ((k == APP_KEY_UP || k == APP_KEY_DOWN) && now - scan->pressedAt >= 400u) {
        scan->pressedAt = now - 300u;   /* held: every 100 ms */
        onKey(scan, k);
    }
}

/* ---- start and exit ---- */

static void loadSettings(struct scanner *scan)
{
    settings_t c;
    API->cfg_load((uint8_t *)&c, sizeof c);
    if (c.magic == CFG_MAGIC && c.channel < CHANNELS && c.band < BANDS && c.mode <= USB &&
        (c.band == CENTER_BAND || (c.flags & FLAG_ALL)) && c.flags <= 3u &&
        c.sq >= SQ_MIN && c.sq <= SQ_MAX) {
        scan->cfg.magic = c.magic;
        scan->cfg.channel = c.channel;
        scan->cfg.band = c.band;
        scan->cfg.mode = c.mode;
        scan->cfg.flags = c.flags;
        scan->cfg.sq = c.sq;
        for (uint8_t i = 0; i < sizeof c.skipped; ++i)
            scan->cfg.skipped[i] = c.skipped[i];
        return;
    }
    scan->cfg.magic = CFG_MAGIC;
    scan->cfg.channel = CHANNEL_19;
    scan->cfg.band = CENTER_BAND;
    scan->cfg.mode = AM;
    scan->cfg.sq = SQ_DEFAULT;
}

static void waitKeyRelease(struct scanner *scan)
{
    for (uint8_t quiet = 0; quiet < 2u; ) {
        quiet = API->get_key() == APP_KEY_INVALID ? (uint8_t)(quiet + 1u) : 0u;
        API->delay_ms(10);
        API->backlight_update();
    }
}

__attribute__((section(".text.entry"), used))
void app_main(const app_api_t *api)
{
    struct scanner state;
    struct scanner *scan = &state;
    volatile uint8_t *bytes = (volatile uint8_t *)scan;
    for (size_t i = 0; i < sizeof state; ++i)
        bytes[i] = 0;
    scan->api = api;
    API->backlight_on();
    loadSettings(scan);

    scan->last = NONE;
    scan->key = APP_KEY_MENU;       /* the launch key may still be held */
    scan->audio = true;             /* unknown at launch: the first setAudio(scan, false) mutes */
    selectVhfPath(scan);
    setModulation(scan);
    tune(scan);

    uint32_t batteryAt = 0;
    for (scan->running = true; scan->running; ) {
        const uint32_t now = API->ticks_ms();

        pollKeys(scan, now);
        if (!scan->running)
            break;
        track(scan, now);

        if (now - batteryAt >= 1000u) {
            batteryAt = now;
            API->battery_sample();
        }
        if (scan->scan || scan->state == RECEIVING)
            API->backlight_on();
        if (scan->redraw || now - scan->drawnAt >= 200u) {
            scan->drawnAt = now;
            draw(scan);
        }
        API->delay_ms(10);
        API->backlight_update();
    }

    API->audio_path(false);
    waitKeyRelease(scan);
    API->cfg_save((const uint8_t *)&scan->cfg, sizeof scan->cfg);
}
