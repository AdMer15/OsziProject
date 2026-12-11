/*
 * scope_overlay.c
 *
 *  Created on: Jan 18, 2026
 *      Author: chris
 */

#include "scope_overlay.h"
#include "scope_config.h"
#include "scope_layout.h"
#include "tft_port.h"
#include <stdio.h>
#include <stdlib.h>

#define CHAR_W 7   /* Font_7x10 */

int32_t ScopeOverlay_CountsToMv(int32_t counts, uint8_t range)
{
    float v = (float)counts * SCOPE_VREF_V / 4096.0f / (SCOPE_ATTEN * scope_range_gain[range]);
    return (int32_t)(v * 1000.0f + (v >= 0 ? 0.5f : -0.5f));
}

int32_t ScopeOverlay_VdivMv(uint8_t range)
{
    /* 8 Teilungen = voller ADC-Bereich */
    return ScopeOverlay_CountsToMv(4096 / SCOPE_DIV_Y, range);
}

/* mV als Text: "1.20V", "-350mV" (ohne printf-Gleitkomma) */
static void fmt_mv(char *b, size_t n, int32_t mv)
{
    int32_t a = labs(mv);
    if (a >= 1000)
        snprintf(b, n, "%s%ld.%02ldV", mv < 0 ? "-" : "", (long)(a / 1000), (long)((a % 1000) / 10));
    else
        snprintf(b, n, "%ldmV", (long)mv);
}

static void fmt_time(char *b, size_t n, uint32_t us)
{
    if (us >= 1000) snprintf(b, n, "%lums", (unsigned long)(us / 1000));
    else            snprintf(b, n, "%luus", (unsigned long)us);
}

static void item(int32_t x, int32_t y, const char *t, uint16_t fg, uint8_t selected)
{
    TFT_DrawString(x, y, t, fg, selected ? SCOPE_SEL_BG : SCOPE_BG, 1);
}

void ScopeOverlay_DrawStatic(void)
{
    TFT_FillRect(0, 0, SCOPE_SCREEN_W, SCOPE_HEADER_H, SCOPE_BG);
    TFT_FillRect(0, SCOPE_SCREEN_H - SCOPE_FOOTER_H, SCOPE_SCREEN_W, SCOPE_FOOTER_H, SCOPE_BG);
    /* Raender links/rechts neben dem Raster */
    TFT_FillRect(0, SCOPE_HEADER_H, SCOPE_GRID_LEFT, SCOPE_SCREEN_H - SCOPE_HEADER_H - SCOPE_FOOTER_H, SCOPE_BG);
    TFT_FillRect(SCOPE_GRID_RIGHT + 1, SCOPE_HEADER_H, SCOPE_SCREEN_W - SCOPE_GRID_RIGHT - 1,
                 SCOPE_SCREEN_H - SCOPE_HEADER_H - SCOPE_FOOTER_H, SCOPE_BG);
}

void ScopeOverlay_DrawHeader(const ScopeState *s)
{
    char b[32], v[16];
    const int32_t y = 5;

    for (uint8_t ch = 0; ch < 2; ch++) {
        uint16_t c = (ch == 0) ? SCOPE_CH1_COLOR : SCOPE_CH2_COLOR;
        if (s->mask & (1u << ch)) {
            fmt_mv(v, sizeof(v), ScopeOverlay_VdivMv(s->range[ch]));
            snprintf(b, sizeof(b), "CH%u %-7s", ch + 1, v);
        } else {
            snprintf(b, sizeof(b), "CH%u aus   ", ch + 1);
            c = SCOPE_TEXT_DIM;
        }
        item(4 + ch * 82, y, b, c, s->sel == (ch == 0 ? SEL_CH1 : SEL_CH2));
    }

    fmt_time(v, sizeof(v), scope_timebase_us[s->tb]);
    snprintf(b, sizeof(b), "T %-6s", v);
    item(170, y, b, SCOPE_TEXT, s->sel == SEL_TIME);

    item(240, y, s->run ? " RUN " : "STOP ", s->run ? 0x07E0 : 0xF800, 0);
    item(282, y, s->triggered ? "TRIG" : "AUTO", s->triggered ? SCOPE_TEXT : SCOPE_TEXT_DIM, 0);
}

void ScopeOverlay_DrawFooter(const ScopeState *s)
{
    char b[48], v[16], p1[16], p2[16];
    const int32_t y = SCOPE_SCREEN_H - SCOPE_FOOTER_H + 6;
    uint8_t src = s->trig_src;
    int32_t zero = (src == 0) ? SCOPE_ADC_ZERO_CH1 : SCOPE_ADC_ZERO_CH2;

    fmt_mv(v, sizeof(v), ScopeOverlay_CountsToMv(s->trig_level - zero, s->range[src]));
    snprintf(b, sizeof(b), "Trig CH%u %c %-7s", src + 1, s->trig_rising ? '/' : '\\', v);
    item(4, y, b, src == 0 ? SCOPE_CH1_COLOR : SCOPE_CH2_COLOR, s->sel == SEL_TRIG);

    fmt_mv(p1, sizeof(p1), s->vpp_mv[0]);
    fmt_mv(p2, sizeof(p2), s->vpp_mv[1]);
    snprintf(b, sizeof(b), "Vpp %-7s", (s->mask & 1) ? p1 : "-");
    item(150, y, b, SCOPE_CH1_COLOR, 0);
    snprintf(b, sizeof(b), "Vpp %-7s", (s->mask & 2) ? p2 : "-");
    item(235, y, b, SCOPE_CH2_COLOR, 0);
}
