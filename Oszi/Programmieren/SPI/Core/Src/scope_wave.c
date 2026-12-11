/*
 * scope_wave.c
 *
 *  Created on: Jan 18, 2026
 *      Author: chris
 */

#include "scope_wave.h"
#include "scope_config.h"
#include "ili9341.h"

/* Das Display erwartet RGB565 mit hoeherwertigem Byte zuerst */
#define SWAP16(c) ((uint16_t)(((c) >> 8) | ((c) << 8)))

static uint16_t col[SCOPE_WAVE_H];

int16_t ScopeWave_AdcToRow(int32_t adc)
{
    int32_t r;
    if (adc < 0) adc = 0;
    if (adc > SCOPE_ADC_MAX) adc = SCOPE_ADC_MAX;
    r = (SCOPE_WAVE_H - 1) - (adc * (SCOPE_WAVE_H - 1) + SCOPE_ADC_MAX / 2) / SCOPE_ADC_MAX;
    return (int16_t)r;
}

static void span(int16_t a, int16_t b, uint16_t c)
{
    if (a > b) { int16_t t = a; a = b; b = t; }
    if (a < 0) a = 0;
    if (b > SCOPE_WAVE_H - 1) b = SCOPE_WAVE_H - 1;
    for (int16_t i = a; i <= b; i++) col[i] = c;
}

void ScopeWave_DrawFrame(const int16_t y[2][SCOPE_WAVE_W], uint8_t mask,
                         int16_t trig_row, uint16_t trig_color)
{
    const int32_t dx = (SCOPE_WAVE_W - 1) / SCOPE_DIV_X;   /* 30 px pro Teilung */
    const int32_t dy = (SCOPE_WAVE_H - 1) / SCOPE_DIV_Y;   /* 25 px pro Teilung */
    const uint16_t bg   = SWAP16(SCOPE_BG);
    const uint16_t grid = SWAP16(SCOPE_GRID);
    const uint16_t bold = SWAP16(SCOPE_GRID_BOLD);
    const uint16_t c1   = SWAP16(SCOPE_CH1_COLOR);
    const uint16_t c2   = SWAP16(SCOPE_CH2_COLOR);
    const uint16_t ct   = SWAP16(trig_color);

    for (int32_t x = 0; x < SCOPE_WAVE_W; x++) {
        /* Hintergrund und Raster */
        if (x % dx == 0) {
            uint16_t g = (x == (SCOPE_WAVE_W - 1) / 2) ? bold : grid;
            for (int32_t r = 0; r < SCOPE_WAVE_H; r++) col[r] = g;
        } else {
            for (int32_t r = 0; r < SCOPE_WAVE_H; r++) col[r] = bg;
            for (int32_t r = 0; r < SCOPE_WAVE_H; r += dy)
                col[r] = (r == (SCOPE_WAVE_H - 1) / 2) ? bold : grid;
            /* Feinteilung auf den Mittellinien */
            if (x % (dx / 5) == 0) {
                int32_t m = (SCOPE_WAVE_H - 1) / 2;
                col[m - 1] = bold; col[m + 1] = bold;
            }
        }
        if (((SCOPE_WAVE_W - 1) / 2) == x) {
            for (int32_t r = 0; r < SCOPE_WAVE_H; r += dy / 5) col[r] = bold;
        }

        /* Trigger-Pegel als kleines Dreieck am linken Rand */
        if (x < 5 && trig_row >= 0) span(trig_row - (4 - x), trig_row + (4 - x), ct);

        /* Kurven: senkrechte Linie vom vorigen zum aktuellen Punkt */
        if (mask & 0x02) span(x ? y[1][x - 1] : y[1][0], y[1][x], c2);
        if (mask & 0x01) span(x ? y[0][x - 1] : y[0][0], y[0][x], c1);

        ILI9341_DrawImage(SCOPE_GRID_LEFT + x, SCOPE_GRID_TOP, 1, SCOPE_WAVE_H, col);
    }
}
