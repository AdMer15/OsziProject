/*
 * scope_overlay.h
 *
 *  Created on: Jan 18, 2026
 *      Author: chris
 *
 *  Kopf- und Fusszeile mit den aktuellen Einstellungen.
 */

#ifndef INC_SCOPE_OVERLAY_H_
#define INC_SCOPE_OVERLAY_H_

#include <stdint.h>

/* Was der Drehgeber gerade verstellt (Taste MODE schaltet weiter) */
typedef enum {
    SEL_TIME = 0,   /* Zeitbasis */
    SEL_CH1,        /* Messbereich CH1 */
    SEL_CH2,        /* Messbereich CH2 */
    SEL_TRIG,       /* Trigger-Pegel */
    SEL_COUNT
} ScopeSel;

typedef struct {
    uint8_t  run;           /* 1 = laeuft, 0 = angehalten */
    uint8_t  mask;          /* Bit0 = CH1, Bit1 = CH2 sichtbar */
    uint8_t  range[2];      /* 0 = x1, 1 = x4, 2 = x16 */
    uint8_t  tb;            /* Index in scope_timebase_us */
    uint8_t  sel;           /* ScopeSel */
    uint8_t  trig_src;      /* 0 = CH1, 1 = CH2 */
    uint8_t  trig_rising;   /* 1 = steigende Flanke */
    int32_t  trig_level;    /* ADC-Wert 0..4095 */
    uint8_t  triggered;     /* letztes Bild war getriggert */
    int32_t  vpp_mv[2];     /* Spitze-Spitze am Eingang in mV */
} ScopeState;

/* Volt pro Teilung am BNC-Eingang in mV fuer einen Messbereich */
int32_t ScopeOverlay_VdivMv(uint8_t range);
/* ADC-Differenz -> mV am BNC-Eingang */
int32_t ScopeOverlay_CountsToMv(int32_t counts, uint8_t range);

void ScopeOverlay_DrawStatic(void);
void ScopeOverlay_DrawHeader(const ScopeState *s);
void ScopeOverlay_DrawFooter(const ScopeState *s);

#endif /* INC_SCOPE_OVERLAY_H_ */
