// SPDX-License-Identifier: Apache-2.0
#include "app_api.h"

enum {
    REG_RX_STATUS = 0x0C,
    REG_DSP_ENABLE = 0x31,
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

static void draw(const app_api_t *api, uint16_t hz, const char *status)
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
    api->print_normal(status, 0, 127, 5);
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
    uint32_t battery_time = api->ticks_ms();
    bool ptt_armed = false;
    bool ptt_handled = false;
    bool transmitting = false;
    bool speaker = false;
    const char *status = is_fm ? "RX" : "Select FM on VFO";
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
            status = released ? "RX" : "TX timeout";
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
                status = "RX";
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
                        status = "TX";
                    } else {
                        api->tx_end();
                        api->set_af(APP_AF_FM);
                        set_scrambler(api, hz, original_word);
                        status = "RX";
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
            draw(api, hz, status);
            redraw = false;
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
