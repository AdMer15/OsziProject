/*
 * scope_hw.c
 *
 * Siehe scope_hw.h. Alle Peripherie-Initialisierungen fuer das Messen
 * liegen hier (nicht in main.c), damit ein Neu-Generieren mit CubeMX
 * sie nicht ueberschreibt.
 */
#include "scope_hw.h"
#include "scope_config.h"
#include "main.h"

ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;
TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim6;

static volatile uint8_t capture_done;
static uint32_t actual_rate;

/* ---------------- Pins ---------------- */
#define GA1_PORT GPIOB
#define GA1_PIN  GPIO_PIN_6
#define GB1_PORT GPIOB
#define GB1_PIN  GPIO_PIN_7
#define GA2_PORT GPIOA
#define GA2_PIN  GPIO_PIN_3
#define GB2_PORT GPIOA
#define GB2_PIN  GPIO_PIN_12

static GPIO_TypeDef * const btn_port[BTN_COUNT] = { GPIOA,       GPIOA,       GPIOB,      GPIOA };
static const uint16_t       btn_pin[BTN_COUNT]  = { GPIO_PIN_10, GPIO_PIN_11, GPIO_PIN_5, GPIO_PIN_4 };

static void gpio_init(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Messbereich-Schalter: Ausgaenge, Start mit x1 (beide aus) */
    HAL_GPIO_WritePin(GPIOB, GA1_PIN | GB1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GA2_PIN | GB2_PIN, GPIO_PIN_RESET);
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Pin   = GA1_PIN | GB1_PIN;
    HAL_GPIO_Init(GPIOB, &g);
    g.Pin   = GA2_PIN | GB2_PIN;
    HAL_GPIO_Init(GPIOA, &g);

    /* Taster: Eingang mit Pull-up, gedrueckt = LOW */
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLUP;
    g.Pin  = GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_4;
    HAL_GPIO_Init(GPIOA, &g);
    g.Pin  = GPIO_PIN_5;
    HAL_GPIO_Init(GPIOB, &g);
}

/* ---------------- Drehgeber (TIM1, Encoder-Modus) ---------------- */
static void encoder_init(void)
{
    TIM_Encoder_InitTypeDef e = {0};
    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 0;
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = 0xFFFF;
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    e.EncoderMode = TIM_ENCODERMODE_TI12;
    e.IC1Polarity = TIM_ICPOLARITY_RISING;
    e.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    e.IC1Prescaler = TIM_ICPSC_DIV1;
    e.IC1Filter = 10;
    e.IC2Polarity = TIM_ICPOLARITY_RISING;
    e.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    e.IC2Prescaler = TIM_ICPSC_DIV1;
    e.IC2Filter = 10;
    if (HAL_TIM_Encoder_Init(&htim1, &e) != HAL_OK) Error_Handler();
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
}

void HAL_TIM_Encoder_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1) {
        GPIO_InitTypeDef g = {0};
        __HAL_RCC_TIM1_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
        g.Pin = GPIO_PIN_8 | GPIO_PIN_9;
        g.Mode = GPIO_MODE_AF_PP;
        g.Pull = GPIO_PULLUP;
        g.Speed = GPIO_SPEED_FREQ_LOW;
        g.Alternate = GPIO_AF1_TIM1;
        HAL_GPIO_Init(GPIOA, &g);
    }
}

/* ---------------- ADC1 + DMA + TIM6 ---------------- */
static void tim6_init(void)
{
    TIM_MasterConfigTypeDef m = {0};
    htim6.Instance = TIM6;
    htim6.Init.Prescaler = 0;
    htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim6.Init.Period = 1000;
    htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim6) != HAL_OK) Error_Handler();
    m.MasterOutputTrigger = TIM_TRGO_UPDATE;
    m.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &m) != HAL_OK) Error_Handler();
}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6) {
        __HAL_RCC_TIM6_CLK_ENABLE();
    }
}

static void adc_init(void)
{
    ADC_ChannelConfTypeDef c = {0};

    __HAL_RCC_DMA1_CLK_ENABLE();
    HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV1;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;
    hadc1.Init.LowPowerAutoWait = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.NbrOfConversion = 2;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
    hadc1.Init.OversamplingMode = DISABLE;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) Error_Handler();

    c.SamplingTime = ADC_SAMPLETIME_6CYCLES_5;
    c.SingleDiff = ADC_SINGLE_ENDED;
    c.OffsetNumber = ADC_OFFSET_NONE;
    c.Offset = 0;
    c.Channel = ADC_CHANNEL_5;          /* PA0 = CH1 */
    c.Rank = ADC_REGULAR_RANK_1;
    if (HAL_ADC_ConfigChannel(&hadc1, &c) != HAL_OK) Error_Handler();
    c.Channel = ADC_CHANNEL_6;          /* PA1 = CH2 */
    c.Rank = ADC_REGULAR_RANK_2;
    if (HAL_ADC_ConfigChannel(&hadc1, &c) != HAL_OK) Error_Handler();

    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK) Error_Handler();
}

void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        GPIO_InitTypeDef g = {0};
        __HAL_RCC_ADC_CONFIG(RCC_ADCCLKSOURCE_SYSCLK);
        __HAL_RCC_ADC_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
        g.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        g.Mode = GPIO_MODE_ANALOG_ADC_CONTROL;
        g.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOA, &g);

        hdma_adc1.Instance = DMA1_Channel1;
        hdma_adc1.Init.Request = DMA_REQUEST_0;
        hdma_adc1.Init.Direction = DMA_PERIPH_TO_MEMORY;
        hdma_adc1.Init.PeriphInc = DMA_PINC_DISABLE;
        hdma_adc1.Init.MemInc = DMA_MINC_ENABLE;
        hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
        hdma_adc1.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
        hdma_adc1.Init.Mode = DMA_NORMAL;
        hdma_adc1.Init.Priority = DMA_PRIORITY_HIGH;
        if (HAL_DMA_Init(&hdma_adc1) != HAL_OK) Error_Handler();
        __HAL_LINKDMA(hadc, DMA_Handle, hdma_adc1);
    }
}

void DMA1_Channel1_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_adc1);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        HAL_TIM_Base_Stop(&htim6);
        capture_done = 1;
    }
}

void ScopeHw_StartCapture(uint16_t *buf, uint32_t n, uint32_t fs)
{
    uint32_t clk = HAL_RCC_GetPCLK1Freq();   /* APB1-Vorteiler = 1 -> Timertakt = PCLK1 */
    uint32_t ticks, psc;

    if (fs == 0) fs = 1;
    ticks = clk / fs;
    if (ticks < 2) ticks = 2;
    psc = (ticks + 65535U) / 65536U;         /* kleinster Vorteiler, der passt */
    if (psc == 0) psc = 1;
    ticks /= psc;
    actual_rate = clk / (psc * ticks);

    capture_done = 0;
    HAL_TIM_Base_Stop(&htim6);
    __HAL_TIM_SET_PRESCALER(&htim6, psc - 1);
    __HAL_TIM_SET_AUTORELOAD(&htim6, ticks - 1);
    __HAL_TIM_SET_COUNTER(&htim6, 0);
    htim6.Instance->EGR = TIM_EGR_UG;        /* Vorteiler sofort uebernehmen */
    __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);

    HAL_ADC_Stop_DMA(&hadc1);
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)buf, n * 2U) != HAL_OK) Error_Handler();
    /* Halbzeit-Interrupt wird nicht gebraucht */
    __HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_HT);
    HAL_TIM_Base_Start(&htim6);
}

uint8_t ScopeHw_CaptureDone(void)
{
    return capture_done;
}

void ScopeHw_StopCapture(void)
{
    HAL_TIM_Base_Stop(&htim6);
    HAL_ADC_Stop_DMA(&hadc1);
}

uint32_t ScopeHw_ActualRate(void)
{
    return actual_rate;
}

/* ---------------- Messbereich ---------------- */
void ScopeHw_SetRange(uint8_t ch, uint8_t range)
{
    GPIO_PinState a = (range == 1) ? GPIO_PIN_SET : GPIO_PIN_RESET;
    GPIO_PinState b = (range == 2) ? GPIO_PIN_SET : GPIO_PIN_RESET;
    if (ch == 0) {
        HAL_GPIO_WritePin(GA1_PORT, GA1_PIN, a);
        HAL_GPIO_WritePin(GB1_PORT, GB1_PIN, b);
    } else {
        HAL_GPIO_WritePin(GA2_PORT, GA2_PIN, a);
        HAL_GPIO_WritePin(GB2_PORT, GB2_PIN, b);
    }
}

/* ---------------- Taster ---------------- */
static uint8_t  btn_stable[BTN_COUNT];
static uint8_t  btn_last_raw[BTN_COUNT];
static uint32_t btn_change_ms[BTN_COUNT];
static uint8_t  btn_event[BTN_COUNT];

void ScopeHw_PollButtons(void)
{
    uint32_t now = HAL_GetTick();
    for (int i = 0; i < BTN_COUNT; i++) {
        uint8_t raw = (HAL_GPIO_ReadPin(btn_port[i], btn_pin[i]) == GPIO_PIN_RESET);
        if (raw != btn_last_raw[i]) {
            btn_last_raw[i] = raw;
            btn_change_ms[i] = now;
        } else if (raw != btn_stable[i] && (now - btn_change_ms[i]) >= SCOPE_DEBOUNCE_MS) {
            btn_stable[i] = raw;
            if (raw) btn_event[i] = 1;
        }
    }
}

uint8_t ScopeHw_ButtonPressed(ScopeButton b)
{
    uint8_t e = btn_event[b];
    btn_event[b] = 0;
    return e;
}

/* ---------------- Drehgeber auslesen ---------------- */
static int32_t enc_rest;

int32_t ScopeHw_EncoderDelta(void)
{
    static uint16_t last;
    uint16_t now = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
    int16_t diff = (int16_t)(now - last);
    int32_t steps;
    last = now;
    enc_rest += diff;
    steps = enc_rest / SCOPE_ENC_COUNTS_PER_STEP;
    enc_rest -= steps * SCOPE_ENC_COUNTS_PER_STEP;
    return steps;
}

/* ---------------- Gesamt-Init ---------------- */
void ScopeHw_Init(void)
{
    gpio_init();
    encoder_init();
    tim6_init();
    adc_init();
    ScopeHw_SetRange(0, 0);
    ScopeHw_SetRange(1, 0);
}
