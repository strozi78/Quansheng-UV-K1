// SPDX-License-Identifier: Apache-2.0
#include "app_api.h"

enum {
    FM = 0, // ModulationMode_t in v7.0.0
    WIDE = 0,
    REG_RX_STATUS = 0x0C,
    REG_TX_LINK = 0x30,
    REG_TONE_CONTROL = 0x70,
    REG_TONE_FREQUENCY = 0x71,
    RX_SQUELCH_OPEN = 1u << 1,
    TX_LINK_TONE_NO_MIC = 0xC3FA,
    TONE1_ENABLE = 1u << 15,
    PTT_DEBOUNCE_MS = 60,
    TX_LIMIT_MS = 60000,
    TONAL_GAP_MS = 12,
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
    {"2 Apollo",   1, {{2475, 85}}},
    {"3 Classic",  2, {{1540, 80}, {1310, 80}}},
    {"4 Fifth",    2, {{700, 65}, {1050, 80}}},
    {"5 Chime",    3, {{880, 55}, {1109, 55}, {1319, 75}}},
};

enum { PRESET_COUNT = sizeof(presets) / sizeof(presets[0]) };

static void show(const app_api_t *api, uint8_t selected, const char *status, bool tx)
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
    api->print_normal(status, 0, 127, 5);
    api->print_normal("MENU: Play  EXIT", 0, 127, 6);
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
    const char *idle = fm ? "RX" : "Select FM for TX";
    const char *status = idle;
    uint8_t selected;
    api->cfg_load(&selected, 1);
    if (selected >= PRESET_COUNT)
        selected = 0;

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
            status = timeout ? "TX timeout" : idle;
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
                status = idle;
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
                        status = "TX";
                    } else {
                        restore_rx(api, fm);
                        status = idle;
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
                api->cfg_save(&selected, 1);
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
            show(api, selected, status, transmitting);
            redraw = false;
        }
        previous_key = key;
        api->backlight_update();
        api->delay_ms(10);
    }

    api->audio_path(false);
}
