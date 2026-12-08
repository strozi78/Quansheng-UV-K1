// SPDX-License-Identifier: Apache-2.0
#include "app_api.h"

enum {
    REG_RX_STATUS = 0x0C,
    REG_DSP_ENABLE = 0x31,
    REG_MIC_AMPLITUDE = 0x64,
    REG_SCRAMBLE_FREQ = 0x71,
    RX_SQUELCH_OPEN = 1u << 1,
    DSP_SCRAMBLE_ENABLE = 1u << 1,
    FM = 0, // ModulationMode_t in v7.0.0
    MIN_HZ = 1000,
    STEP_HZ = 50,
    MAX_HZ = 4100,
    LAST_STEP = 1 + (MAX_HZ - MIN_HZ) / STEP_HZ,
    PTT_DEBOUNCE_MS = 60,
    TX_LIMIT_MS = 60000,
    METER_ROW = 5,
    METER_SEGMENTS = 13,
    METER_INTERVAL_MS = 50,
};

static void set_scrambler(const app_api_t *api, uint16_t hz, uint16_t original_word)
{
    uint16_t control = api->bk_read(REG_DSP_ENABLE);
    if (hz) {
        // 13/26 MHz reference. The v7.0.0 shifted multiply overflows above 3173 Hz.
        const uint16_t word = (uint16_t)api->uidivmod((uint32_t)hz * 1032444u + 50000u, 100000u);
        api->bk_write(REG_SCRAMBLE_FREQ, word);
        api->bk_write(REG_DSP_ENABLE, control | DSP_SCRAMBLE_ENABLE);
    } else {
        api->bk_write(REG_DSP_ENABLE, control & ~DSP_SCRAMBLE_ENABLE);
        api->bk_write(REG_SCRAMBLE_FREQ, original_word);
    }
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

static void draw(const app_api_t *api, uint16_t hz, const char *status,
                 bool transmitting, uint8_t *mic_peak)
{
    char label[8] = {'O', 'F', 'F', '\0'};
    if (hz) {
        char *end = api->append_u32(label, hz);
        *end++ = ' ';
        *end++ = 'H';
        *end++ = 'z';
        *end = '\0';
    }

    api->display_clear();
    api->status_clear();
    api->draw_battery();
    api->print_bold("Scrambler", 0, 127, 0);
    api->draw_frequency(api->rx_freq(), 16, 1);
    api->print_string(label, 0, 127, 3, 8);
    draw_meter(api, status, transmitting, mic_peak);
    api->print_normal("F: OFF   EXIT: Back", 0, 127, 6);
    // Avoid the serial viewer path, which can block PTT polling.
    for (unsigned page = 0; page <= 7; ++page)
        api->blit_page(page);
}

__attribute__((section(".text.entry"), used))
void app_main(const app_api_t *api)
{
    app_beam_channel_t channel;
    api->beam_get(&channel);
    const bool is_fm = channel.modulation == FM;
    const uint16_t original_word = api->bk_read(REG_SCRAMBLE_FREQ);
    uint8_t step = 0;
    uint16_t hz = 0;
    uint8_t previous_key = APP_KEY_INVALID;
    int8_t previous_direction = 0;
    uint32_t press_time = 0;
    uint32_t repeat_time = 0;
    uint32_t tx_start = 0;
    uint32_t meter_time = 0;
    uint8_t mic_peak = 0;
    uint32_t battery_time = api->ticks_ms();
    bool ptt_armed = false;
    bool ptt_handled = false;
    bool transmitting = false;
    bool speaker = false;
    const char *status = is_fm ? NULL : "Select FM on VFO";
    bool redraw = true;

    api->backlight_on();
    if (is_fm) {
        api->set_af(APP_AF_FM);
        set_scrambler(api, 0, original_word);
    }

    for (;;) {
        const uint8_t key = api->get_key();
        const uint32_t now = api->ticks_ms();
        const bool released = key != APP_KEY_PTT;
        if (transmitting && (released || now - tx_start >= TX_LIMIT_MS)) {
            api->tx_carrier(false);
            api->tx_mute(true);
            api->tx_end();
            api->set_af(APP_AF_FM);
            set_scrambler(api, hz, original_word);
            transmitting = false;
            status = released ? NULL : "TX timeout";
            mic_peak = 0;
            redraw = true;
        }

        if (key == APP_KEY_EXIT && key != previous_key)
            break;

        const bool carrier = is_fm && !transmitting &&
            (api->bk_read(REG_RX_STATUS) & RX_SQUELCH_OPEN) != 0;

        if (released) {
            if (key == APP_KEY_INVALID)
                ptt_armed = true;
            if (previous_key == APP_KEY_PTT && is_fm) {
                status = NULL;
                redraw = true;
            }
            ptt_handled = false;
        } else if (is_fm && ptt_armed && !ptt_handled) {
            if (previous_key != APP_KEY_PTT)
                press_time = now;
            if (now - press_time >= PTT_DEBOUNCE_MS) {
                ptt_handled = true;
                api->battery_sample();
                if (api->tx_state() || (channel.busy_channel_lock && carrier)) {
                    status = "TX denied";
                } else {
                    api->audio_path(false);
                    speaker = false;
                    api->tx_prepare(); // Configure the VFO with the external PA off.
                    api->tx_mute(true);
                    set_scrambler(api, hz, original_word);
                    api->delay_ms(5);
                    if (api->get_key() == APP_KEY_PTT) {
                        api->tx_carrier(true);
                        api->tx_mute(false);
                        tx_start = api->ticks_ms();
                        transmitting = true;
                        status = NULL;
                    } else {
                        api->tx_end();
                        api->set_af(APP_AF_FM);
                        set_scrambler(api, hz, original_word);
                        status = NULL;
                    }
                }
                redraw = true;
            }
        }

        if (is_fm && released) {
            const int8_t direction = api->nav_dir(key);
            const uint8_t old_step = step;
            if (direction && (direction != previous_direction ||
                              (int32_t)(now - repeat_time) >= 0)) {
                if (direction > 0)
                    step = step == LAST_STEP ? 0 : step + 1;
                else
                    step = step == 0 ? LAST_STEP : step - 1;
                repeat_time = now + (direction == previous_direction ? 90 : 350);
            }
            previous_direction = direction;
            if (key == APP_KEY_F && key != previous_key)
                step = 0;
            if (step != old_step) {
                hz = step ? MIN_HZ + (step - 1u) * STEP_HZ : 0;
                set_scrambler(api, hz, original_word);
                redraw = true;
            }
        } else {
            previous_direction = 0;
        }

        const bool speaker_on = carrier && !transmitting;
        if (speaker_on != speaker) {
            api->audio_path(speaker_on);
            speaker = speaker_on;
        }
        if (!transmitting && now - battery_time >= 1000u) {
            api->battery_sample();
            battery_time = now;
        }
        if (redraw) {
            draw(api, hz, status, transmitting, &mic_peak);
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

    if (is_fm) {
        api->audio_path(false);
        set_scrambler(api, 0, original_word);
    }
}
