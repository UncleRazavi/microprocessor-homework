#include "main.h"
#include <stdio.h>

#define N 4000   //Length of arrays

int A[N], B[N], C1[N], C2[N];

void InitArrays(void)
{
    for (int i = 0; i < N; i++)
    {
        A[i] = i;
        B[i] = 2*i;
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    InitArrays();

    uint32_t t_start, t_end;
    uint32_t scalar_time, simd_time;

    // Scalar addition -------------------------------- First method
    
    t_start = HAL_GetTick();

    for (int i = 0; i < N; i++)
        C1[i] = A[i] + B[i];

    t_end = HAL_GetTick();
    scalar_time = t_end - t_start;


    // SIMD-like addition ---------------------------- Second method
    t_start = HAL_GetTick();

    for (int i = 0; i < N; i += 4)
    {
        C2[i]   = A[i]   + B[i];
        C2[i+1] = A[i+1] + B[i+1];
        C2[i+2] = A[i+2] + B[i+2];
        C2[i+3] = A[i+3] + B[i+3];
    }

    t_end = HAL_GetTick();
    simd_time = t_end - t_start;


    float speedup = (float)scalar_time / (float)simd_time;

    printf("Scalar time  = %lu ms\r\n", scalar_time);
    printf("SIMD-like    = %lu ms\r\n", simd_time);
    printf("Speedup      = %.2f X\r\n", speedup);

    while (1);
}
