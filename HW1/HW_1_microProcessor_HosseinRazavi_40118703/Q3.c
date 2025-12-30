#include "main.h"
#include <stdbool.h>
#include <stdint.h>
#include "stm32f1xx_hal.h"

#define LOCK_GPIO_PORT      GPIOA
#define LOCK_PIN            GPIO_PIN_0   // Relay driving the lock

#define BUTTON_GPIO_PORT    GPIOA
#define BUTTON_PIN          GPIO_PIN_1   // EXTI button (active low, pulled-up)

#define SUPV_GPIO_PORT      GPIOA
#define SUPV_PIN            GPIO_PIN_2   // Supervisor switch (HIGH = enabled)

#define LED_GREEN_PORT      GPIOA
#define LED_GREEN_PIN       GPIO_PIN_3

#define LED_RED_PORT        GPIOA
#define LED_RED_PIN         GPIO_PIN_4

/* Timing*/
#define OPEN_SECONDS                15U       // default open duration in seconds
#define DOUBLE_PRESS_WINDOW_MS      5000U     // 5 seconds to restart/extend open time
#define BUTTON_DEBOUNCE_MS          50U
#define LED_TICK_MS                 200U      // LED state machine tick

/* Allowed windows in minutes since midnight */
#define WIN1_START_MIN  (7*60 + 45)   // 07:45 -> 465
#define WIN1_END_MIN    (12*60 + 0)   // 12:00 -> 720
#define WIN2_START_MIN  (13*60 + 0)   // 13:00 -> 780
#define WIN2_END_MIN    (17*60 + 30)  // 17:30 -> 1050

RTC_HandleTypeDef hrtc;

volatile bool g_rtc_valid = false;
volatile bool g_door_open = false;

/* Millisecond times (HAL_GetTick()) */
static uint32_t s_last_button_ms = 0;
static uint32_t s_door_open_start_ms = 0;
static uint32_t s_last_led_tick_ms = 0;
static uint32_t s_last_blink_toggle_ms = 0;
static bool     s_led_blink_state = false;

static void MX_RTC_Init(void);
static void MX_GPIO_Init(void);
static uint32_t minutes_since_midnight_from_rtc(void);
static bool is_time_in_allowed_window(void);
static void lock_open(void);
static void lock_close(void);
static void update_leds_state(void);


int main(void)
{
    HAL_Init();
    MX_GPIO_Init();
    MX_RTC_Init();

    /*lock is closed on start*/
    lock_close();

    while (1) {

        if ((HAL_GetTick() - s_last_led_tick_ms) >= LED_TICK_MS) {
            s_last_led_tick_ms = HAL_GetTick();
            update_leds_state();
        }

        /* Auto-close door after timeout */
        if (g_door_open) {
            uint32_t elapsed_ms = HAL_GetTick() - s_door_open_start_ms;
            if (elapsed_ms >= (OPEN_SECONDS * 1000U)) {
                lock_close();
            }
        }
}


static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Lock output (PA0) */
    GPIO_InitStruct.Pin = LOCK_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LOCK_GPIO_PORT, &GPIO_InitStruct);

    /* Button (PA1) - EXTI falling edge (active LOW), pull-up */
    GPIO_InitStruct.Pin = BUTTON_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(BUTTON_GPIO_PORT, &GPIO_InitStruct);

    /* Supervisor (PA2) - input with pull-up (HIGH = enabled) */
    GPIO_InitStruct.Pin = SUPV_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(SUPV_GPIO_PORT, &GPIO_InitStruct);

    /* LEDs (PA3 , PA4) */
    GPIO_InitStruct.Pin = LED_GREEN_PIN | LED_RED_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_GREEN_PORT, &GPIO_InitStruct);

    /* Configure and enable EXTI interrupt for PA1 -> EXTI1_IRQn */
    HAL_NVIC_SetPriority(EXTI1_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
}


static void MX_RTC_Init(void)
{
    hrtc.Instance = RTC;
    hrtc.Init.AsynchPrediv = RTC_AUTO_1_SECOND;
    hrtc.Init.OutPut = RTC_OUTPUTSOURCE_NONE;
    if (HAL_RTC_Init(&hrtc) == HAL_OK) {
        g_rtc_valid = true;
    } else {
        g_rtc_valid = false;
    }
}


static uint32_t minutes_since_midnight_from_rtc(void)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};
    if (HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK) return 0;
    if (HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK) return 0;
    return (uint32_t)sTime.Hours * 60U + (uint32_t)sTime.Minutes;
}


static bool is_time_in_allowed_window(void)
{
    if (!g_rtc_valid) return false;
    uint32_t mins = minutes_since_midnight_from_rtc();
    if ((mins >= WIN1_START_MIN && mins < WIN1_END_MIN) ||
        (mins >= WIN2_START_MIN && mins < WIN2_END_MIN)) {
        return true;
    }
    return false;
}


static void lock_open(void)
{
    HAL_GPIO_WritePin(LOCK_GPIO_PORT, LOCK_PIN, GPIO_PIN_SET);
    g_door_open = true;
    s_door_open_start_ms = HAL_GetTick();
}


static void lock_close(void)
{
    HAL_GPIO_WritePin(LOCK_GPIO_PORT, LOCK_PIN, GPIO_PIN_RESET);
    g_door_open = false;
}


/* Called by HAL when an EXTI interrupt occurs on the pin */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin != BUTTON_PIN) return;

    uint32_t now = HAL_GetTick();

    if ((now - s_last_button_ms) < BUTTON_DEBOUNCE_MS) return;
    s_last_button_ms = now;

    /* Supervisor must be enabled (HIGH) */
    if (HAL_GPIO_ReadPin(SUPV_GPIO_PORT, SUPV_PIN) != GPIO_PIN_SET) return;
    /* Time must be inside allowed windows */
    if (!is_time_in_allowed_window()) return;

    if (!g_door_open) {
        lock_open();
    } else {
        /* If pressed again within the double-press window, restart the open timer */
        uint32_t elapsed_ms = now - s_door_open_start_ms;
        if (elapsed_ms <= DOUBLE_PRESS_WINDOW_MS) {
            s_door_open_start_ms = now; /* extend/restart open period */
        }
    }
}


/* LED state machine: called periodically from main loop */
static void update_leds_state(void)
{
    bool supv_enabled = (HAL_GPIO_ReadPin(SUPV_GPIO_PORT, SUPV_PIN) == GPIO_PIN_SET);

    if (!g_rtc_valid) {
        /* RTC invalid: red blinking, green off */
        if ((HAL_GetTick() - s_last_blink_toggle_ms) >= 500U) {
            s_last_blink_toggle_ms = HAL_GetTick();
            s_led_blink_state = !s_led_blink_state;
            HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, s_led_blink_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, GPIO_PIN_RESET);
        }
        return;
    }

    if (!supv_enabled) {
        /* System disabled: red steady */
        HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, GPIO_PIN_SET);
        HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, GPIO_PIN_RESET);
        return;
    }

    /* Normal operation */
    if (g_door_open) {
        /* Door open: green fast blink */
        if ((HAL_GetTick() - s_last_blink_toggle_ms) >= 250U) {
            s_last_blink_toggle_ms = HAL_GetTick();
            s_led_blink_state = !s_led_blink_state;
            HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, s_led_blink_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, GPIO_PIN_RESET);
        }
    } else {
        /* Idle and enabled: green steady */
        HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, GPIO_PIN_SET);
        HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, GPIO_PIN_RESET);
    }
}


/* IRQ handler - calls HAL handler which will in turn call HAL_GPIO_EXTI_Callback */
void EXTI1_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(BUTTON_PIN);
}
