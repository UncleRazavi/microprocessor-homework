#include "main.h"
#include <stdbool.h>
#include <stdint.h>
#include "stm32f1xx_hal.h"


RTC_HandleTypeDef hrtc ; 
bool state = true; 
bool watering = false;
uint32_t watering_start_time = 0;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_RTC_Init(void);

int main(){

    HAL_Init();
    SystemClock_config();
    MX_GPIO_Init();
    MX_RTC_Init();

    RTC_TimeTypeDef stime ; 
    RTC_DateTypeDef sDate ; 

    while(1){

        if (state && !watering){

            HAL_RTC_GetTime(&hrtc , &sTime , RTX_FORMAT_BIN);
            HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN); 


            if ((sTime.Hour ==9 && sTime.Minutes ==0 && sTime.Seconds==0)||(sTime.Hours == 21 && sTime.Minutes ==0 && sTime.Seconds==0))
            {

                HAL_GPIO_WritePin(GPIOA,GPIO_PIN_0 ,GPIO_PIN_SET);
                watering =true ; 
                watering_start_time = HAL_GetTick();

                if (watering && (HAL_GEtTick()-watering_start_time >=600000))
                {
                    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_0,GPIO_PIN_RESET);
                    watering = false;
                }

            }
        }
    }

}

void HAL_GPIO_EXTI(unit16_t GPIO_Pin){

    if(GPIO_Pin == GPIO_PIN_0){
        state = false;
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET); 

    }
}
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);


    GPIO_InitStruct.Pin = GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

static void MX_RTC_Init(void)
{
  hrtc.Instance = RTC;
  hrtc.Init.AsynchPrediv = RTC_AUTO_1_SECOND;
  hrtc.Init.OutPut = RTC_OUTPUTSOURCE_NONE;
  HAL_RTC_Init(&hrtc);
}