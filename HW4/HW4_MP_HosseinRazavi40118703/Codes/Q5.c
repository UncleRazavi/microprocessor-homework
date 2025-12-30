#include "stm32f4xx_hal.h"
#include <stdio.h>

#define TASK_A_PERIOD 1    // ms
#define TASK_B_PERIOD 5    // ms
#define TASK_C_PERIOD 20   // ms

volatile uint32_t ms_tick = 0; //Counter 

uint32_t next_A = 0, next_B = 0, next_C = 0;

uint8_t data_buffer[10];

void TaskA(void){
    uint32_t start = ms_tick;
    for(int i=0;i<10;i++) 
        data_buffer[i] = i;
    uint32_t end = ms_tick;
    printf("Task A Start: %lu End: %lu\n", start, end);
}

void TaskB(void){
    uint32_t start = ms_tick;
    for(int i=0;i<10000;i++)
        data_buffer[0] += i%2;
    uint32_t end = ms_tick;
    printf("Task B Start: %lu End: %lu\n", start, end);
}

void TaskC(void){
    uint32_t start = ms_tick;
    printf("Task C logging at %lu ms\n", start);
    uint32_t end = ms_tick;
    printf("Task C End: %lu\n", end);
}

// ISR SysTick
void SysTick_Handler(void){
    ms_tick++;
}

int main(void){
    HAL_Init();
    SysTick_Config(SystemCoreClock/1000); // 1ms tick

    next_A = ms_tick + TASK_A_PERIOD;
    next_B = ms_tick + TASK_B_PERIOD;
    next_C = ms_tick + TASK_C_PERIOD;

    while(1){
        uint32_t current = ms_tick;

        if(current >= next_A){
            TaskA();
            next_A += TASK_A_PERIOD;
        }

        if(current >= next_B){
            TaskB();
            next_B += TASK_B_PERIOD;
        }

        if(current >= next_C){
            if(current - next_C < TASK_C_PERIOD){
                TaskC();
            } else {
                printf("Task C skipped to maintain deadlines\n");
            }
            next_C += TASK_C_PERIOD;
        }
    }
}
