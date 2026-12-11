/*
 * scope_config.h
 *
 *  Created on: Jan 18, 2026
 *      Author: chris
 *
 *  Einstellungen und Kalibrierwerte fuer das Oszilloskop (Platine v2).
 */

#ifndef INC_SCOPE_CONFIG_H_
#define INC_SCOPE_CONFIG_H_

#include <stdint.h>

#define SCOPE_SCREEN_W 320
#define SCOPE_SCREEN_H 240

/* Farben RGB565 */
#define SCOPE_BG        0x0000
#define SCOPE_TEXT      0xFFFF
#define SCOPE_TEXT_DIM  0x8410
#define SCOPE_GRID      0x4208
#define SCOPE_GRID_BOLD 0x8410
#define SCOPE_SEL_BG    0x39E7   /* Hintergrund des gerade gewaehlten Werts */

#define SCOPE_CH1_COLOR 0xFFE0   /* gelb */
#define SCOPE_CH2_COLOR 0x07FF   /* cyan */

#define SCOPE_MAX_CH 2
#define SCOPE_ADC_MAX 4095

/* ---------------- Analogteil (Schaltplan v2) ----------------
 * BNC -> 910k / 100k auf 1,65 V -> Verstaerker x1 / x4 / x16 -> ADC
 * ADC-Spannung = 1,65 V + U_ein * ATTEN * Verstaerkung                  */
#define SCOPE_VREF_V        3.3f
#define SCOPE_ATTEN         (100.0f / 1010.0f)
#define SCOPE_RANGE_COUNT   3
static const uint8_t scope_range_gain[SCOPE_RANGE_COUNT] = { 1, 4, 16 };

/* ADC-Wert bei 0 V am Eingang (ideal 2048). Mit kurzgeschlossenem
 * Eingang messen und hier eintragen. */
#define SCOPE_ADC_ZERO_CH1  2048
#define SCOPE_ADC_ZERO_CH2  2048

/* ---------------- Bedienung ---------------- */
#define SCOPE_DEBOUNCE_MS          20
#define SCOPE_ENC_COUNTS_PER_STEP  4      /* EC11: 4 Zaehlschritte pro Rastung */
#define SCOPE_TRIG_HYST            40     /* Trigger-Hysterese in ADC-Schritten */
#define SCOPE_TRIG_STEP            41     /* Trigger-Pegel pro Rastung (2 Pixel) */

/* Zeitbasis in Mikrosekunden pro Teilung. 50 us/div braucht 600 kS/s
 * pro Kanal; mehr schafft der ADC bei 32 MHz mit zwei Kanaelen nicht. */
static const uint32_t scope_timebase_us[] = {
    50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000, 50000, 100000
};
#define SCOPE_TIMEBASE_COUNT (sizeof(scope_timebase_us) / sizeof(scope_timebase_us[0]))
#define SCOPE_TIMEBASE_DEFAULT 4   /* 1 ms/div */

#endif /* INC_SCOPE_CONFIG_H_ */
