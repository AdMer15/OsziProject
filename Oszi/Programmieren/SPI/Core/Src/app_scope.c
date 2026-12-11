/*
 * app_scope.c
 *
 *  Created on: Jan 18, 2026
 *      Author: chris
 *
 *  Ablauf:
 *   1. ADC nimmt 2 x 301 Wertepaare auf (TIM6 gibt die Abtastrate vor).
 *   2. Im ersten Teil wird die Trigger-Flanke gesucht; das Bild wird so
 *      ausgeschnitten, dass der Trigger in der Mitte liegt. Ohne Flanke
 *      wird ungetriggert angezeigt (AUTO).
 *   3. Waehrend gezeichnet wird, laeuft schon die naechste Aufnahme.
 *
 *  Bedienung:
 *   MODE    : waehlt, was der Drehgeber verstellt (Zeit, CH1, CH2, Trigger)
 *   CH      : Kanaele anzeigen (beide -> CH1 -> CH2)
 *   RUN     : Anhalten / Weiterlaufen
 *   Drehgeber drehen : gewaehlten Wert aendern
 *   Drehgeber druecken: Trigger-Flanke (bei Trigger) bzw. Trigger-Kanal wechseln
 */

#include "app_scope.h"
#include "tft_port.h"
#include "scope_config.h"
#include "scope_layout.h"
#include "scope_wave.h"
#include "scope_overlay.h"
#include "scope_hw.h"

#define CAP_N (2 * SCOPE_WAVE_W)     /* Wertepaare pro Aufnahme */

static uint16_t   cap[CAP_N * 2];    /* CH1, CH2, CH1, CH2, ... */
static int16_t    rows[2][SCOPE_WAVE_W];
static ScopeState st;
static uint8_t    header_dirty, footer_dirty, have_frame;

static const int32_t adc_zero[2] = { SCOPE_ADC_ZERO_CH1, SCOPE_ADC_ZERO_CH2 };

static uint32_t sample_rate(void)
{
    /* 30 Pixel pro Teilung, ein Wertepaar pro Pixel */
    uint32_t px_per_div = (SCOPE_WAVE_W - 1) / SCOPE_DIV_X;
    return (uint32_t)((1000000ULL * px_per_div) / scope_timebase_us[st.tb]);
}

static void start_capture(void)
{
    ScopeHw_StartCapture(cap, CAP_N, sample_rate());
}

/* Sucht die Trigger-Flanke; Rueckgabe: Index oder -1 */
static int32_t find_trigger(void)
{
    const uint8_t ch = st.trig_src;
    const int32_t lvl = st.trig_level;
    const int32_t half = SCOPE_WAVE_W / 2;
    uint8_t armed = 0;

    for (int32_t i = 0; i < CAP_N - half; i++) {
        int32_t v = cap[2 * i + ch];
        if (st.trig_rising) {
            if (v < lvl - SCOPE_TRIG_HYST) armed = 1;
            else if (armed && v >= lvl && i >= half) return i;
        } else {
            if (v > lvl + SCOPE_TRIG_HYST) armed = 1;
            else if (armed && v <= lvl && i >= half) return i;
        }
    }
    return -1;
}

static void process_capture(void)
{
    int32_t t = find_trigger();
    int32_t start;
    st.triggered = (t >= 0);
    start = st.triggered ? t - SCOPE_WAVE_W / 2 : 0;

    for (uint8_t ch = 0; ch < 2; ch++) {
        int32_t mn = 4095, mx = 0;
        for (int32_t x = 0; x < SCOPE_WAVE_W; x++) {
            int32_t v = cap[2 * (start + x) + ch];
            if (v < mn) mn = v;
            if (v > mx) mx = v;
            rows[ch][x] = ScopeWave_AdcToRow(v);
        }
        st.vpp_mv[ch] = ScopeOverlay_CountsToMv(mx - mn, st.range[ch]);
    }
    have_frame = 1;
}

static void redraw_frame(void)
{
    uint16_t tc = (st.trig_src == 0) ? SCOPE_CH1_COLOR : SCOPE_CH2_COLOR;
    if (!have_frame) {
        for (int x = 0; x < SCOPE_WAVE_W; x++) {
            rows[0][x] = ScopeWave_AdcToRow(adc_zero[0]);
            rows[1][x] = ScopeWave_AdcToRow(adc_zero[1]);
        }
    }
    ScopeWave_DrawFrame((const int16_t (*)[SCOPE_WAVE_W])rows, st.mask,
                        ScopeWave_AdcToRow(st.trig_level), tc);
}

static void handle_input(void)
{
    int32_t d;
    uint8_t restart = 0;

    ScopeHw_PollButtons();

    if (ScopeHw_ButtonPressed(BTN_MODE)) {
        st.sel = (st.sel + 1) % SEL_COUNT;
        /* ausgeblendete Kanaele ueberspringen */
        if (st.sel == SEL_CH1 && !(st.mask & 1)) st.sel = SEL_CH2;
        if (st.sel == SEL_CH2 && !(st.mask & 2)) st.sel = SEL_TRIG;
        header_dirty = footer_dirty = 1;
    }

    if (ScopeHw_ButtonPressed(BTN_CH)) {
        st.mask = (st.mask == 3) ? 1 : (st.mask == 1) ? 2 : 3;
        if (!(st.mask & (1u << st.trig_src))) st.trig_src ^= 1;
        if (st.sel == SEL_CH1 && !(st.mask & 1)) st.sel = SEL_CH2;
        if (st.sel == SEL_CH2 && !(st.mask & 2)) st.sel = SEL_CH1;
        header_dirty = footer_dirty = 1;
        if (!st.run) redraw_frame();
    }

    if (ScopeHw_ButtonPressed(BTN_RUN)) {
        st.run = !st.run;
        if (st.run) restart = 1;
        else ScopeHw_StopCapture();
        header_dirty = 1;
    }

    if (ScopeHw_ButtonPressed(BTN_ENC)) {
        if (st.sel == SEL_TRIG) {
            st.trig_rising = !st.trig_rising;
        } else if (st.mask == 3) {
            st.trig_src ^= 1;
        }
        footer_dirty = 1;
    }

    d = ScopeHw_EncoderDelta();
    if (d != 0) {
        switch (st.sel) {
        case SEL_TIME: {
            int32_t n = (int32_t)st.tb + d;
            if (n < 0) n = 0;
            if (n >= (int32_t)SCOPE_TIMEBASE_COUNT) n = SCOPE_TIMEBASE_COUNT - 1;
            if (n != st.tb) { st.tb = (uint8_t)n; restart = 1; header_dirty = 1; }
            break;
        }
        case SEL_CH1:
        case SEL_CH2: {
            uint8_t ch = (st.sel == SEL_CH1) ? 0 : 1;
            int32_t n = (int32_t)st.range[ch] + d;     /* rechts = empfindlicher */
            if (n < 0) n = 0;
            if (n >= SCOPE_RANGE_COUNT) n = SCOPE_RANGE_COUNT - 1;
            if (n != st.range[ch]) {
                st.range[ch] = (uint8_t)n;
                ScopeHw_SetRange(ch, st.range[ch]);
                restart = 1; header_dirty = footer_dirty = 1;
            }
            break;
        }
        case SEL_TRIG: {
            int32_t n = st.trig_level + d * SCOPE_TRIG_STEP;
            if (n < 0) n = 0;
            if (n > SCOPE_ADC_MAX) n = SCOPE_ADC_MAX;
            st.trig_level = n;
            footer_dirty = 1;
            if (!st.run) redraw_frame();
            break;
        }
        default:
            break;
        }
    }

    if (restart && st.run) start_capture();
}

void AppScope_Init(void)
{
    TFT_Init();
    TFT_FillScreen(SCOPE_BG);
    ScopeOverlay_DrawStatic();

    st.run = 1;
    st.mask = 3;
    st.range[0] = 0;
    st.range[1] = 0;
    st.tb = SCOPE_TIMEBASE_DEFAULT;
    st.sel = SEL_TIME;
    st.trig_src = 0;
    st.trig_rising = 1;
    st.trig_level = SCOPE_ADC_ZERO_CH1;

    ScopeHw_Init();
    redraw_frame();
    ScopeOverlay_DrawHeader(&st);
    ScopeOverlay_DrawFooter(&st);
    start_capture();
}

void AppScope_Loop(void)
{
    handle_input();

    if (st.run && ScopeHw_CaptureDone()) {
        uint8_t was_triggered = st.triggered;
        process_capture();
        start_capture();          /* naechste Aufnahme laeuft, waehrend gezeichnet wird */
        redraw_frame();
        footer_dirty = 1;         /* Vpp neu */
        if (was_triggered != st.triggered) header_dirty = 1;
    }

    if (header_dirty) { ScopeOverlay_DrawHeader(&st); header_dirty = 0; }
    if (footer_dirty) { ScopeOverlay_DrawFooter(&st); footer_dirty = 0; }
}
