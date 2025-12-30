/* PINS : 
   PA11 = CAN_RX  
   PA12 = CAN_TX  
   PC13 = LED (Active-Low)
   PA0  = Push Button 
*/


#include "stm32f1xx_hal.h"
#include <string.h>

#define LED_PORT   GPIOC
#define LED_PIN    GPIO_PIN_13   // Active-Low
#define BUTTON_PIN GPIO_PIN_0
#define BUTTON_PORT GPIOA

CAN_HandleTypeDef hcan;

void SystemClock_Config_HSI(void);
void MX_GPIO_Init(void);
void MX_CAN_Init(void);
void Error_Handler(void);
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan);

int main(void)
{
    HAL_Init();
    SystemClock_Config_HSI();
    MX_GPIO_Init();
    MX_CAN_Init();

    if (HAL_CAN_Start(&hcan) != HAL_OK)
        Error_Handler();

    if (HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
        Error_Handler();

    while (1)
    {
    }
}

void SystemClock_Config_HSI(void)
{
    RCC_OscInitTypeDef RCC_Osc = {0};
    RCC_ClkInitTypeDef RCC_Clk = {0};

    RCC_Osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_Osc.HSIState = RCC_HSI_ON;
    RCC_Osc.HSICalibrationValue = 16;
    RCC_Osc.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&RCC_Osc) != HAL_OK)
        Error_Handler();

    RCC_Clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_Clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    RCC_Clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_Clk.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_Clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_Clk, FLASH_LATENCY_0) != HAL_OK)
        Error_Handler();

    SystemCoreClockUpdate();
}

void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* LED PC13 */
    GPIO_InitStruct.Pin = LED_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET); // LED (Active-Low)

    /* Button PA0: input with Pull-Up, EXTI interrupt on both edges */
    GPIO_InitStruct.Pin = BUTTON_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(BUTTON_PORT, &GPIO_InitStruct);

    /* EXTI0 */
    HAL_NVIC_SetPriority(EXTI0_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

void MX_CAN_Init(void)
{
    __HAL_RCC_CAN1_CLK_ENABLE();

    hcan.Instance = CAN1;
    hcan.Init.Prescaler = 8;               // HSI=8MHz → Baud ≈ 500kbps 
    hcan.Init.Mode = CAN_MODE_LOOPBACK;    //  Loopback
    hcan.Init.SyncJumpWidth = CAN_SJW_1TQ;
    hcan.Init.TimeSeg1 = CAN_BS1_13TQ;
    hcan.Init.TimeSeg2 = CAN_BS2_2TQ;
    hcan.Init.TimeTriggeredMode = DISABLE;
    hcan.Init.AutoBusOff = DISABLE;
    hcan.Init.AutoWakeUp = DISABLE;
    hcan.Init.AutoRetransmission = ENABLE;
    hcan.Init.ReceiveFifoLocked = DISABLE;
    hcan.Init.TransmitFifoPriority = DISABLE;

    if (HAL_CAN_Init(&hcan) != HAL_OK)
        Error_Handler();

    CAN_FilterTypeDef filter = {0};
    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;

    filter.FilterIdHigh = (0x321 << 5);
    filter.FilterIdLow = 0x0000;
    filter.FilterMaskIdHigh = 0xFFFF;  
    filter.FilterMaskIdLow = 0xFFFF;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    filter.FilterActivation = ENABLE;

    if (HAL_CAN_ConfigFilter(&hcan, &filter) != HAL_OK)
        Error_Handler();
}

void CAN_SendFrame(uint32_t std_id, const char *data)
{
    CAN_TxHeaderTypeDef txHeader;
    uint8_t txData[8];
    uint32_t txMailbox;

    memset(&txHeader, 0, sizeof(txHeader));
    txHeader.StdId = std_id;
    txHeader.IDE = CAN_ID_STD;
    txHeader.RTR = CAN_RTR_DATA;
    txHeader.DLC = strlen(data);  
    memcpy(txData, data, txHeader.DLC);

    if (HAL_CAN_AddTxMessage(&hcan, &txHeader, txData, &txMailbox) != HAL_OK)
    {
        Error_Handler();
    }

    while (HAL_CAN_IsTxMessagePending(&hcan, txMailbox));
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BUTTON_PIN)
    {
        GPIO_PinState state = HAL_GPIO_ReadPin(BUTTON_PORT, BUTTON_PIN);
        if (state == GPIO_PIN_RESET)
        {
            CAN_SendFrame(0x321, "on");
        }
        else
        {
            CAN_SendFrame(0x321, "off");
        }
    }
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef rxHeader;
    uint8_t rxData[8];

    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, rxData) != HAL_OK)
        return;

    rxData[rxHeader.DLC] = '\0';  

    if (strcmp((char*)rxData, "on") == 0)
    {
        HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET); //  (Active-Low)
    }
    else if (strcmp((char*)rxData, "off") == 0)
    {
        HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
    }
    else
    {
    }
}

void EXTI0_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(BUTTON_PIN);
}

void USB_LP_CAN1_RX0_IRQHandler(void)
{
    HAL_CAN_IRQHandler(&hcan);
}

void Error_Handler(void)
{
    while (1)
    {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
        HAL_Delay(200);
    }
}

