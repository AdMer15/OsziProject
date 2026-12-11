/*
 * scope_hw.h
 *
 * Hardware-Anbindung fuer die Platine OsziFrontEnd_v2:
 *  - ADC1 (PA0 = CH1, PA1 = CH2), getaktet von TIM6, Daten per DMA
 *  - Messbereich je Kanal ueber 74LVC1G66 (CH1: PB6/PB7, CH2: PA3/PA12)
 *  - Drehgeber an TIM1 (PA8/PA9), Taster des Drehgebers an PA4
 *  - Taster MODE (PA10), CH (PA11), RUN (PB5), alle gegen GND
 */
#ifndef INC_SCOPE_HW_H_
#define INC_SCOPE_HW_H_

#include <stdint.h>
#include "stm32l4xx_hal.h"

#if !defined(HAL_ADC_MODULE_ENABLED) || !defined(HAL_TIM_MODULE_ENABLED)
#error "ADC und TIM muessen in stm32l4xx_hal_conf.h aktiviert sein (in CubeMX: ADC1 und TIM1/TIM6 einschalten)"
#endif

typedef enum {
    BTN_MODE = 0,
    BTN_CH,
    BTN_RUN,
    BTN_ENC,
    BTN_COUNT
} ScopeButton;

void     ScopeHw_Init(void);

/* Messbereich: 0 = x1, 1 = x4, 2 = x16 */
void     ScopeHw_SetRange(uint8_t ch, uint8_t range);

/* Taster: 1 = gedrueckt (entprellt, mit ScopeHw_PollButtons aktualisiert) */
void     ScopeHw_PollButtons(void);
uint8_t  ScopeHw_ButtonPressed(ScopeButton b);   /* Flanke: einmal 1 pro Druck */

/* Drehgeber: Rastungen seit dem letzten Aufruf (+ = rechts) */
int32_t  ScopeHw_EncoderDelta(void);

/* Erfassung: n Wertepaare (CH1, CH2) mit Abtastrate fs (Paare/s) nach buf */
void     ScopeHw_StartCapture(uint16_t *buf, uint32_t n, uint32_t fs);
uint8_t  ScopeHw_CaptureDone(void);
void     ScopeHw_StopCapture(void);
uint32_t ScopeHw_ActualRate(void);   /* tatsaechlich eingestellte Abtastrate */

extern ADC_HandleTypeDef hadc1;
extern DMA_HandleTypeDef hdma_adc1;
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim6;

#endif /* INC_SCOPE_HW_H_ */
