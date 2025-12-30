#include "main.h"
#include <stdio.h>

int data[100];

void GenerateData(void)
{
    for (int i = 0; i < 100; i++)
        data[i] = i * 3;
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    GenerateData();

    uint32_t start, end;
    uint32_t time;
    uint32_t sum;
    uint32_t avg = 0;

    for (int k = 0; k < 20; k++)    
    {
        uint32_t wait_until = HAL_GetTick() + 5;
        while (HAL_GetTick() < wait_until);   //5ms

        start = HAL_GetTick();

        sum = 0;

        for (int i = 0; i < 100; i++)
            sum += data[i];

        end = HAL_GetTick();
        time = end - start;

        avg += time;

        if (time > 1)
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 1); 

        printf("Run %d: %lu ms\n", k+1, time);
    }

    avg /= 20;
    printf("Average time = %lu ms\n", avg);

    while (1);
}
