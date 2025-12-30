#include "fatfs.h"
#include "rtc.h"
#include "adc.h"
#include "main.h"
#include <string.h>

FATFS   fs;         
FIL     file;      
UINT    bw;        
char    line[64];   
int     line_count = 0;

void Error_LED_Blink(void)
{
    while (1)
    {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        HAL_Delay(300);
    }
}

uint32_t Get_ADC_Value(void)
{
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    return HAL_ADC_GetValue(&hadc1);
}

void Get_Time_String(char *buffer)
{
    RTC_TimeTypeDef t;
    RTC_DateTypeDef d;

    HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN);

    sprintf(buffer, "%02d-%02d-%02d %02d:%02d:%02d",
            d.Year, d.Month, d.Date,
            t.Hours, t.Minutes, t.Seconds);
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_RTC_Init();
    MX_ADC1_Init();
    MX_FATFS_Init();

    if (f_mount(&fs, "", 1) != FR_OK)
        Error_LED_Blink();

    if (f_open(&file, "log.txt", FA_OPEN_APPEND | FA_WRITE) != FR_OK)
        Error_LED_Blink();

    while (1)
    {
        char timebuf[32];
        Get_Time_String(timebuf);

        uint32_t adc_val = Get_ADC_Value();

        sprintf(line, "%s | ADC = %lu\r\n", timebuf, adc_val);

        f_write(&file, line, strlen(line), &bw);

        line_count++;

        if (line_count >= 5)
        {
            f_sync(&file);
            line_count = 0;
        }

        HAL_Delay(2000);  

    f_close(&file);
    f_mount(NULL, "", 1);

    while (1);
}
