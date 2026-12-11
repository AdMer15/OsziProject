/*
 * scope_wave.h
 *
 *  Created on: Jan 18, 2026
 *      Author: chris
 *
 *  Zeichnet Raster und Kurven spaltenweise (eine SPI-Uebertragung pro Spalte,
 *  dadurch kein Flackern und kein komplettes Loeschen des Bildschirms).
 */

#ifndef INC_SCOPE_WAVE_H_
#define INC_SCOPE_WAVE_H_

#include <stdint.h>
#include "scope_layout.h"

#define SCOPE_WAVE_W (SCOPE_GRID_RIGHT - SCOPE_GRID_LEFT + 1)   /* 301 Spalten */
#define SCOPE_WAVE_H (SCOPE_GRID_BOTTOM - SCOPE_GRID_TOP + 1)   /* 201 Zeilen  */

/* ADC-Wert (0..4095) -> Zeile im Raster (0 = oben) */
int16_t ScopeWave_AdcToRow(int32_t adc);

/* y[ch][x]: Zeile je Spalte. mask: Bit0 = CH1 sichtbar, Bit1 = CH2 sichtbar.
 * trig_row: Zeile des Trigger-Pegels, trig_color: Farbe der Markierung. */
void ScopeWave_DrawFrame(const int16_t y[2][SCOPE_WAVE_W], uint8_t mask,
                         int16_t trig_row, uint16_t trig_color);

#endif /* INC_SCOPE_WAVE_H_ */
