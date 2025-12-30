#define SPI1_SCK_PORT    GPIOA
#define SPI1_SCK_PIN     GPIO_PIN_5   // PA5
#define SPI1_MISO_PORT   GPIOA
#define SPI1_MISO_PIN    GPIO_PIN_6   // PA6
#define SPI1_MOSI_PORT   GPIOA
#define SPI1_MOSI_PIN    GPIO_PIN_7   // PA7
#define MAX31855_CS_PORT GPIOA
#define MAX31855_CS_PIN  GPIO_PIN_4   // PA4 as CS

#define UART1_TX_PORT    GPIOA
#define UART1_TX_PIN     GPIO_PIN_9   // PA9
#define UART1_RX_PORT    GPIOA
#define UART1_RX_PIN     GPIO_PIN_10  // PA10


#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

SPI_HandleTypeDef hspi1;
UART_HandleTypeDef huart1;

volatile int current_setpoint = 20; 
volatile uint8_t uart_rx_byte;
#define RX_BUF_SZ 32
volatile char rx_buf[RX_BUF_SZ];
volatile uint8_t rx_idx = 0;

void SystemClock_Config_HSI_8MHz(void);
void MX_GPIO_Init(void);
void MX_SPI1_Init(void);
void MX_USART1_UART_Init(void);
void Error_Handler(void);
void MAX31855_read_and_report(void);
int32_t read_MAX31855_raw32(void, uint8_t *out_bytes);
void delay_ms_busy(uint32_t ms); /* uses DWT cycle counter */


int main(void)
{
    HAL_Init();

    SystemClock_Config_HSI_8MHz();

    MX_GPIO_Init();
    MX_SPI1_Init();
    MX_USART1_UART_Init();


    HAL_UART_Receive_IT(&huart1, (uint8_t *)&uart_rx_byte, 1);

    HAL_GPIO_WritePin(MAX31855_CS_PORT, MAX31855_CS_PIN, GPIO_PIN_SET);

    while (1)
    {
        MAX31855_read_and_report();

        delay_ms_busy(1000);
    }
}

/* ---------- Peripheral inits ---------- */

void SystemClock_Config_HSI_8MHz(void)
{
    /* HSI ON, SYSCLK = HSI (8 MHz), AHB prescaler = 1, APB1 = 2 (default) APB2 = 1*/
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Initializes the CPU, AHB and APB busses clocks */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = 16;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) { Error_Handler(); }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI; /* 8 MHz */
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;     /* AHB = 8 MHz */
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;      /* APB1 = 4 MHz (SPI1 on APB2) */
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;      /* APB2 = 8 MHz */
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK) { Error_Handler(); }

    /* update SystemCoreClock variable */
    SystemCoreClockUpdate();
}

void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* SPI1 SCK, MOSI, MISO - AF push-pull or input as appropriate */
    /* SCK PA5, MOSI PA7 as AF push-pull */
    GPIO_InitStruct.Pin = SPI1_SCK_PIN | SPI1_MOSI_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(SPI1_SCK_PORT, &GPIO_InitStruct);

    /* MISO as input floating */
    GPIO_InitStruct.Pin = SPI1_MISO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(SPI1_MISO_PORT, &GPIO_InitStruct);

    /* CS pin as GPIO output (manual) */
    GPIO_InitStruct.Pin = MAX31855_CS_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(MAX31855_CS_PORT, &GPIO_InitStruct);
    HAL_GPIO_WritePin(MAX31855_CS_PORT, MAX31855_CS_PIN, GPIO_PIN_SET);

    /* UART1 TX PA9 as AF push-pull, RX PA10 input floating */
    GPIO_InitStruct.Pin = UART1_TX_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(UART1_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = UART1_RX_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(UART1_RX_PORT, &GPIO_InitStruct);
}

void MX_SPI1_Init(void)
{
    __HAL_RCC_SPI1_CLK_ENABLE();

    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES; /* full duplex */
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW; /* CPOL = 0 */
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;     /* CPHA = 0 */
    hspi1.Init.NSS = SPI_NSS_SOFT;             /* CS handled manually */
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8; /* 8MHz/8 = 1MHz */
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    if (HAL_SPI_Init(&hspi1) != HAL_OK) { Error_Handler(); }
}

void MX_USART1_UART_Init(void)
{
    __HAL_RCC_USART1_CLK_ENABLE();
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK) { Error_Handler(); }
}


void MAX31855_read_and_report(void)
{
    uint8_t rx[4];
    uint32_t raw32 = 0;
    int32_t measured_int = 0;
    char outmsg[64];

    /* perform SPI exchange: CS low, send 4 dummy bytes (0x00) and read 4 bytes, CS high */
    HAL_GPIO_WritePin(MAX31855_CS_PORT, MAX31855_CS_PIN, GPIO_PIN_RESET);
    uint8_t tx_dummy[4] = {0x00, 0x00, 0x00, 0x00};

    if (HAL_SPI_TransmitReceive(&hspi1, tx_dummy, rx, 4, 100) != HAL_OK)
    {

        HAL_GPIO_WritePin(MAX31855_CS_PORT, MAX31855_CS_PIN, GPIO_PIN_SET);
        const char fault_msg[] = "FAULT\r\n";
        HAL_UART_Transmit(&huart1, (uint8_t*)fault_msg, strlen(fault_msg), HAL_MAX_DELAY);
        return;
    }
    HAL_GPIO_WritePin(MAX31855_CS_PORT, MAX31855_CS_PIN, GPIO_PIN_SET);

    raw32 = ((uint32_t)rx[0] << 24) | ((uint32_t)rx[1] << 16) | ((uint32_t)rx[2] << 8) | ((uint32_t)rx[3]);

    
    if ( (raw32 >> 16) & 0x1 )
    {
        const char fault_msg[] = "FAULT\r\n";
        HAL_UART_Transmit(&huart1, (uint8_t*)fault_msg, strlen(fault_msg), HAL_MAX_DELAY);
        return;
    }


    uint32_t temp14 = (raw32 >> 18) & 0x3FFF; /* 14 bits */
    int32_t temp_signed;
    if (temp14 & (1 << 13)) /* negative */
    {
        /* sign-extend 14-bit to 32-bit */
        temp_signed = (int32_t)(temp14 | 0xFFFFC000);
    }
    else
    {
        temp_signed = (int32_t)temp14;
    }

    /* temperature = temp_signed * 0.25 */
    float temp_c = (float)temp_signed * 0.25f;

    /* round to nearest integer */
    measured_int = (int32_t)lrintf(temp_c);

    /*  error: setpoint - measured */
    int err = current_setpoint - measured_int;

    /* send measurement report: "MEAS xxx, SP yyy, E zzz\r\n" */
    snprintf(outmsg, sizeof(outmsg), "MEAS %d, SP %d, E %d\r\n", measured_int, current_setpoint, err);
    HAL_UART_Transmit(&huart1, (uint8_t*)outmsg, strlen(outmsg), HAL_MAX_DELAY);
}


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        char c = (char)uart_rx_byte;

        if ( (c >= '0' && c <= '9') || c == '+' || c == '-' || c == ' ' )
        {
            if (rx_idx < (RX_BUF_SZ - 1))
            {
                rx_buf[rx_idx++] = c;
            }
            /* else ignore overflow */
        }
        else if (c == '\r' || c == '\n')
        {
            /* terminate and parse */
            rx_buf[rx_idx] = '\0';
            /* trim leading spaces */
            char *s = (char*)rx_buf;
            while (*s == ' ') s++;
            int val = atoi(s);
            char out[32];
            if (val >= 20 && val <= 500)
            {
                current_setpoint = val;
                int n = snprintf(out, sizeof(out), "SET %d\r\n", current_setpoint);
                HAL_UART_Transmit(&huart1, (uint8_t*)out, n, HAL_MAX_DELAY);
            }
            else
            {
                const char rej[] = "REJECT\r\n";
                HAL_UART_Transmit(&huart1, (uint8_t*)rej, strlen(rej), HAL_MAX_DELAY);
            }
            /* reset buffer */
            rx_idx = 0;
            rx_buf[0] = '\0';
        }
        else
        {}

        HAL_UART_Receive_IT(&huart1, (uint8_t *)&uart_rx_byte, 1);
    }
}

/* ---------- Busy-wait delay using DWT cycle counter ---------- */
void delay_ms_busy(uint32_t ms)
{
    uint32_t cycles_per_ms = SystemCoreClock / 1000U;
    uint32_t start = DWT->CYCCNT;
    uint32_t wait = cycles_per_ms * ms;
    while ((uint32_t)(DWT->CYCCNT - start) < wait) { __NOP(); }
}

void Error_Handler(void)
{
    while (1) { __NOP(); }
}

void USART1_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart1);
}

/* END OF FILE */
