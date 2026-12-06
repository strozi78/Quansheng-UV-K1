// SPDX-License-Identifier: Apache-2.0
#include "app_api.h"

enum {
    FM = 0, // ModulationMode_t in v7.0.0
    WIDE = 0,
    REG_RX_STATUS = 0x0C,
    REG_TX_LINK = 0x30,
    REG_MIC_AMPLITUDE = 0x64,
    REG_TONE_CONTROL = 0x70,
    REG_TONE_FREQUENCY = 0x71,
    RX_SQUELCH_OPEN = 1u << 1,
    TX_LINK_TONE_NO_MIC = 0xC3FA,
    TONE1_ENABLE = 1u << 15,
    PTT_DEBOUNCE_MS = 60,
    TX_LIMIT_MS = 60000,
    TONAL_GAP_MS = 12,
    METER_ROW = 5,
    METER_SEGMENTS = 13,
    METER_INTERVAL_MS = 50,
    PRESET_CONFIG_V11_TAG = 0x52,
    PRESET_CONFIG_TAG = 0x53,
};

typedef struct {
    uint16_t hz;
    uint8_t ms;
} note_t;

typedef struct {
    char name[16];
    uint8_t count;
    note_t note[3];
} preset_t;

static const preset_t presets[] = {
    {"1 Soft",     1, {{850, 100}}},
    {"2 Mellow",   1, {{600, 110}}},
    {"3 Apollo",   1, {{2475, 85}}},
    {"4 Classic",  2, {{1540, 80}, {1310, 80}}},
    {"5 Drop",     2, {{1200, 65}, {800, 85}}},
    {"6 Fifth",    2, {{700, 65}, {1050, 80}}},
    {"7 Step",     3, {{700, 55}, {880, 55}, {1050, 75}}},
    {"8 Fall",     3, {{1320, 55}, {990, 55}, {660, 75}}},
    {"9 Chime",    3, {{880, 55}, {1109, 55}, {1319, 75}}},
};

enum { PRESET_COUNT = sizeof(presets) / sizeof(presets[0]) };

static uint8_t load_preset(const app_api_t *api)
{
    static const uint8_t v10_positions[] = {0, 2, 3, 5, 8};
    static const uint8_t v11_positions[] = {0, 1, 2, 3, 4, 6, 7, 5, 8};
    uint8_t config[2] = {0xFF, 0xFF};
    api->cfg_load(config, sizeof(config));

    if (config[1] == PRESET_CONFIG_TAG)
        return config[0] < PRESET_COUNT ? config[0] : 0;
    if (config[1] == PRESET_CONFIG_V11_TAG)
        return config[0] < sizeof(v11_positions) ? v11_positions[config[0]] : 0;
    return config[0] < sizeof(v10_positions) ? v10_positions[config[0]] : 0;
}

static uint8_t mic_level(const app_api_t *api)
{
    // Use the firmware's REG_64 microphone amplitude and logarithmic scaling.
    static const uint8_t segments[] = {0, 0, 0, 1, 1, 2, 3, 4, 5, 6, 8, 9, 11, 13, 13, 13};
    const uint16_t amplitude = api->bk_read(REG_MIC_AMPLITUDE);
    uint32_t level = amplitude > 18 ? (uint32_t)(amplitude - 18) * 16u : 0;
    if (level > 32768u)
        level = 32768u;
    ++level;

    uint8_t exponent = 0;
    while ((level >>= 1) != 0)
        ++exponent;
    return segments[exponent];
}

static void draw_meter(const app_api_t *api, const char *status, bool tx, uint8_t *mic_peak)
{
    uint8_t *row = api->fb[METER_ROW];
    for (unsigned x = 0; x < 128; ++x)
        row[x] = 0;

    if (status) {
        api->print_normal(status, 0, 127, METER_ROW);
        return;
    }

    char label[7];
    label[0] = 'S';
    label[1] = '0';
    label[2] = '\0';
    uint8_t segments = 0;
    if (tx) {
        const uint8_t level = mic_level(api);
        if (level >= *mic_peak)
            *mic_peak = level;
        else
            --*mic_peak;
        segments = *mic_peak;
        api->print_normal("MIC", 2, 0, METER_ROW);
    } else {
        const int16_t dbm = api->rssi_dbm();
        if (dbm >= -93) {
            uint8_t over = dbm > -53 ? 40 : dbm + 93;
            label[1] = '9';
            if (over) {
                label[2] = '+';
                *api->append_u32(label + 3, over) = '\0';
            }
            segments = 9u + (uint8_t)api->uidivmod(over, 10);
        } else if (dbm >= -141) {
            segments = api->uidivmod((uint32_t)(dbm + 147), 6);
            label[1] += segments;
        }
        api->print_normal(label, 2, 0, METER_ROW);
    }

    for (uint8_t n = 0; n < METER_SEGMENTS; ++n) {
        unsigned x = 44u + 6u * n;
        for (unsigned column = 0; column < 4; ++column)
            row[x + column] = n < segments ? 0x7Eu : 0x40u;
    }
}

static void show(const app_api_t *api, uint8_t selected, const char *status, bool tx,
                 bool fm, uint8_t *mic_peak)
{
    const preset_t *preset = &presets[selected];
    char pitches[18];
    char *end = pitches;
    for (uint8_t i = 0; i < preset->count; ++i) {
        if (i)
            *end++ = '/';
        end = api->append_u32(end, preset->note[i].hz);
    }
    *end++ = ' ';
    *end++ = 'H';
    *end++ = 'z';
    *end = '\0';

    api->status_clear();
    api->draw_battery();
    api->display_clear();
    api->print_bold("Roger Beep", 0, 127, 0);
    api->draw_frequency(tx ? api->tx_freq() : api->rx_freq(), 16, 1);
    api->print_bold(preset->name, 0, 127, 3);
    api->print_normal(pitches, 0, 127, 4);
    draw_meter(api, status, tx, mic_peak);
    api->print_normal(fm ? "MENU: Play  EXIT" : "Select FM for TX", 0, 127, 6);
    // Keep PTT polling independent of K5Viewer's blocking serial display.
    for (unsigned page = 0; page <= 7; ++page)
        api->blit_page(page);
}

static void restore_rx(const app_api_t *api, bool fm)
{
    api->tx_end();
    if (fm)
        api->set_af(APP_AF_FM);
}

static void preview(const app_api_t *api, const preset_t *preset, bool fm)
{
    // Local audio only. The external PA stays disabled throughout preview.
    api->tx_carrier(false);
    for (uint8_t i = 0; i < preset->count; ++i) {
        if (i)
            api->delay_ms(TONAL_GAP_MS);
        api->play_tone(preset->note[i].hz, preset->note[i].ms);
    }
    restore_rx(api, fm);
}

static void send_roger(const app_api_t *api, const preset_t *preset, bool wide)
{
    api->tx_mute(true);
    const uint16_t saved_tone_control = api->bk_read(REG_TONE_CONTROL);
    const uint16_t saved_tone_frequency = api->bk_read(REG_TONE_FREQUENCY);

    // Mirror the v7 native Roger tone path while the same carrier stays keyed.
    api->set_af(APP_AF_MUTE);
    api->bk_write(REG_TX_LINK, TX_LINK_TONE_NO_MIC);
    api->delay_ms(50);
    api->bk_write(REG_TONE_CONTROL, TONE1_ENABLE | ((wide ? 32u : 66u) << 8));

    for (uint8_t i = 0; i < preset->count; ++i) {
        if (i)
            api->delay_ms(TONAL_GAP_MS);
        const uint32_t hz = preset->note[i].hz;
        const uint16_t word = (uint16_t)api->uidivmod(hz * 1032444u + 50000u, 100000u);
        api->bk_write(REG_TONE_FREQUENCY, word);
        api->tx_mute(false);
        api->delay_ms(preset->note[i].ms);
        api->tx_mute(true);
    }

    api->tx_carrier(false);
    api->bk_write(REG_TONE_CONTROL, saved_tone_control);
    api->bk_write(REG_TONE_FREQUENCY, saved_tone_frequency);
}

__attribute__((section(".text.entry"), used))
void app_main(const app_api_t *api)
{
    app_beam_channel_t channel;
    api->beam_get(&channel);
    const bool fm = channel.modulation == FM;
    const bool wide = channel.channel_bandwidth == WIDE;
    const char *status = NULL;
    uint8_t selected = load_preset(api);
    uint8_t mic_peak = 0;
    uint32_t meter_time = 0;

    uint8_t previous_key = APP_KEY_INVALID;
    uint32_t press_time = 0;
    uint32_t tx_start = 0;
    bool ptt_armed = false;
    bool transmitting = false;
    bool speaker = false;
    bool redraw = true;

    api->backlight_on();
    if (fm)
        api->set_af(APP_AF_FM);

    for (;;) {
        const uint8_t key = api->get_key();
        const uint32_t now = api->ticks_ms();
        const bool timeout = transmitting && now - tx_start >= TX_LIMIT_MS;
        if (transmitting && (key != APP_KEY_PTT || timeout)) {
            if (key == APP_KEY_INVALID && !timeout) {
                send_roger(api, &presets[selected], wide);
            } else {
                api->tx_carrier(false);
                api->tx_mute(true);
            }
            restore_rx(api, fm);
            transmitting = false;
            ptt_armed = false;
            status = timeout ? "TX timeout" : NULL;
            mic_peak = 0;
            redraw = true;
        }

        if (key == APP_KEY_EXIT)
            break;

        const bool carrier = fm && !transmitting &&
            (api->bk_read(REG_RX_STATUS) & RX_SQUELCH_OPEN) != 0;
        if (key == APP_KEY_INVALID) {
            // After a Roger tail, require an idle key sample taken after the tail.
            if (previous_key != APP_KEY_PTT)
                ptt_armed = true;
            if (previous_key == APP_KEY_PTT && !redraw) {
                status = NULL;
                redraw = true;
            }
        }

        if (key == APP_KEY_PTT && fm && ptt_armed && !transmitting) {
            if (previous_key != APP_KEY_PTT)
                press_time = now;
            if (now - press_time >= PTT_DEBOUNCE_MS) {
                ptt_armed = false;
                api->battery_sample();
                status = "TX denied";
                if (!api->tx_state() && !(channel.busy_channel_lock && carrier)) {
                    api->audio_path(false);
                    speaker = false;
                    api->tx_prepare();
                    api->tx_mute(true);
                    if (api->get_key() == APP_KEY_PTT) {
                        api->tx_carrier(true);
                        api->tx_mute(false);
                        tx_start = api->ticks_ms();
                        transmitting = true;
                        status = NULL;
                    } else {
                        restore_rx(api, fm);
                        status = NULL;
                    }
                }
                redraw = true;
            }
        }

        if (!transmitting && key != previous_key) {
            const int8_t direction = api->nav_dir(key);
            if (direction) {
                if (direction > 0)
                    selected = selected == PRESET_COUNT - 1 ? 0 : selected + 1;
                else
                    selected = selected == 0 ? PRESET_COUNT - 1 : selected - 1;
                const uint8_t config[] = {selected, PRESET_CONFIG_TAG};
                api->cfg_save(config, sizeof(config));
                redraw = true;
            }
            if (key == APP_KEY_MENU) {
                api->audio_path(false);
                speaker = false;
                preview(api, &presets[selected], fm);
                ptt_armed = false;
            }
        }

        const bool speaker_on = carrier && !transmitting;
        if (speaker_on != speaker) {
            api->audio_path(speaker_on);
            speaker = speaker_on;
        }
        if (redraw) {
            show(api, selected, status, transmitting, fm, &mic_peak);
            redraw = false;
            meter_time = api->ticks_ms();
        } else if (!status && now - meter_time >= METER_INTERVAL_MS) {
            draw_meter(api, NULL, transmitting, &mic_peak);
            api->blit_page(METER_ROW + 1);
            meter_time = now;
        }
        previous_key = key;
        api->backlight_update();
        api->delay_ms(10);
    }

    api->audio_path(false);
}
