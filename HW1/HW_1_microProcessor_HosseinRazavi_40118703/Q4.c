#include<main.h>
#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

#define LED_LOW_PIN      GPIO_PIN_0   // PA0
#define LED_MED_PIN      GPIO_PIN_1   // PA1
#define LED_HIGH_PIN     GPIO_PIN_2   // PA2
#define LED_GREEN_PIN    GPIO_PIN_3   // PA3 
#define LED_RED_PIN      GPIO_PIN_4   // PA4 
#define BUTTON_PIN       GPIO_PIN_13  // PC13

#define LED_PORT         GPIOA
#define BUTTON_PORT      GPIOC

typedef enum {
    MODE_OFF,
    MODE_LOW,
    MODE_MEDIUM,
    MODE_HIGH,
    MODE_AUTO,
    MODE_ERROR
} LightMode;

LightMode currentMode = MODE_AUTO;

RTC_HandleTypeDef hrtc;

/* Local prototypes */
static void MX_GPIO_Init(void);
static void MX_RTC_Init(void);

void SetLightLevel(LightMode mode) {

    HAL_GPIO_WritePin(LED_PORT, LED_LOW_PIN,  GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_PORT, LED_MED_PIN,  GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_PORT, LED_HIGH_PIN, GPIO_PIN_RESET);

    switch (mode) {
        case MODE_LOW:
            HAL_GPIO_WritePin(LED_PORT, LED_LOW_PIN, GPIO_PIN_SET);
            break;

        case MODE_MEDIUM:
            HAL_GPIO_WritePin(LED_PORT, LED_LOW_PIN,  GPIO_PIN_SET);
            HAL_GPIO_WritePin(LED_PORT, LED_MED_PIN,  GPIO_PIN_SET);
            break;

        case MODE_HIGH:
            HAL_GPIO_WritePin(LED_PORT, LED_LOW_PIN,  GPIO_PIN_SET);
            HAL_GPIO_WritePin(LED_PORT, LED_MED_PIN,  GPIO_PIN_SET);
            HAL_GPIO_WritePin(LED_PORT, LED_HIGH_PIN, GPIO_PIN_SET);
            break;

        case MODE_OFF:
            break;

        default:
            break;
    }
}

/* Initialize GPIO pins used by the application */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Enable GPIO clocks */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* Configure LED pins PA0..PA4 as push-pull outputs */
    GPIO_InitStruct.Pin = LED_LOW_PIN | LED_MED_PIN | LED_HIGH_PIN | LED_GREEN_PIN | LED_RED_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);

    /* Configure button PC13 as input with pull-up */
    GPIO_InitStruct.Pin = BUTTON_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(BUTTON_PORT, &GPIO_InitStruct);
}

/* Initialize basic RTC instance */
static void MX_RTC_Init(void)
{
    hrtc.Instance = RTC;
    hrtc.Init.AsynchPrediv = RTC_AUTO_1_SECOND;
    hrtc.Init.OutPut = RTC_OUTPUTSOURCE_NONE;
    if (HAL_RTC_Init(&hrtc) != HAL_OK) {
        /* Initialization failed, application can set error state if needed */
        currentMode = MODE_ERROR;
    }
}

bool GetRTCHour(uint8_t *hour) {
    RTC_TimeTypeDef sTime;
    if (HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN) == HAL_OK) {
        *hour = sTime.Hours;
        return true;
    }
    return false;
}

LightMode GetAutoLevel(uint8_t hour) {
    if (hour >= 6 && hour < 17)
        return MODE_HIGH;
    else if (hour >= 17 && hour < 23)
        return MODE_MEDIUM;
    else
        return MODE_LOW;
}

void BlinkRedLED(void) {
    HAL_GPIO_WritePin(LED_PORT, LED_RED_PIN, GPIO_PIN_SET);
    HAL_Delay(300);
    HAL_GPIO_WritePin(LED_PORT, LED_RED_PIN, GPIO_PIN_RESET);
    HAL_Delay(700);
}

void ManualModeNext(void) {
    switch (currentMode) {
        case MODE_OFF:    currentMode = MODE_LOW;    break;
        case MODE_LOW:    currentMode = MODE_MEDIUM; break;
        case MODE_MEDIUM: currentMode = MODE_HIGH;   break;
        case MODE_HIGH:   currentMode = MODE_AUTO;   break;
        case MODE_AUTO:   currentMode = MODE_OFF;    break;
        default:          currentMode = MODE_OFF;    break;
    }
}

int main(void) {
    HAL_Init();
    /* Initialize GPIOs and RTC */
    MX_GPIO_Init();
    MX_RTC_Init();

    uint8_t hour = 0;
    bool rtc_valid = false;
    uint32_t lastButtonState = 1, buttonState;
    uint32_t debounce = 0;

    while (1) {

        buttonState = HAL_GPIO_ReadPin(BUTTON_PORT, BUTTON_PIN);
        if (buttonState == 0 && lastButtonState == 1 && HAL_GetTick() - debounce > 200) {
            ManualModeNext();
            debounce = HAL_GetTick();
        }
        lastButtonState = buttonState;

        if (currentMode == MODE_AUTO) {
            rtc_valid = GetRTCHour(&hour);
            if (!rtc_valid) {
                currentMode = MODE_ERROR;
            } else {
                SetLightLevel(GetAutoLevel(hour));
                HAL_GPIO_WritePin(LED_PORT, LED_GREEN_PIN, GPIO_PIN_SET);
            }
        } else if (currentMode == MODE_ERROR) {
            BlinkRedLED();

            if (GetRTCHour(&hour)) {
                currentMode = MODE_AUTO;
            }
        } else {
            SetLightLevel(currentMode);
            HAL_GPIO_WritePin(LED_PORT, LED_GREEN_PIN, GPIO_PIN_RESET);
        }
    }
}