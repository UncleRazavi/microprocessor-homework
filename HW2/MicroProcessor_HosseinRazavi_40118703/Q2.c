#include "stm32f1xx_hal.h"
#include <stdio.h>

#define SEG_A_PIN              GPIO_PIN_0
#define SEG_B_PIN              GPIO_PIN_1
#define SEG_C_PIN              GPIO_PIN_2
#define SEG_D_PIN              GPIO_PIN_3
#define SEG_E_PIN              GPIO_PIN_4
#define SEG_F_PIN              GPIO_PIN_5
#define SEG_G_PIN              GPIO_PIN_6
#define SEG_PORT               GPIOB
#define SEG_ACTIVE_HIGH        1          // 1 = Active High, 0 = Active Low

#define DIGIT_LEFT_PIN          GPIO_PIN_7
#define DIGIT_RIGHT_PIN         GPIO_PIN_8
#define DIGIT_PORT              GPIOB
#define DIGIT_ACTIVE_HIGH       1

I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart1;


const uint8_t segment_map[10] = {
    0b00111111, // 0 -> a+b+c+d+e+f
    0b00000110, // 1 -> b+c
    0b01011011, // 2 -> a+b+d+e+g
    0b01001111, // 3 -> a+b+c+d+g
    0b01100110, // 4 -> b+c+f+g
    0b01101101, // 5 -> a+c+d+f+g
    0b01111101, // 6 -> a+c+d+e+f+g
    0b00000111, // 7 -> a+b+c
    0b01111111, // 8 -> a+b+c+d+e+f+g
    0b01101111  // 9 -> a+b+c+d+f+g
};

void display_digit(uint8_t digit, uint8_t is_left) {
    uint8_t seg_value;
    if (digit > 9) {
        seg_value = 0; // نمایش خطا
    } else {
        seg_value = segment_map[digit];
    }
    
    HAL_GPIO_WritePin(SEG_PORT, SEG_A_PIN, (seg_value & 0x01) ? SEG_ACTIVE_HIGH : !SEG_ACTIVE_HIGH);
    HAL_GPIO_WritePin(SEG_PORT, SEG_B_PIN, (seg_value & 0x02) ? SEG_ACTIVE_HIGH : !SEG_ACTIVE_HIGH);
    HAL_GPIO_WritePin(SEG_PORT, SEG_C_PIN, (seg_value & 0x04) ? SEG_ACTIVE_HIGH : !SEG_ACTIVE_HIGH);
    HAL_GPIO_WritePin(SEG_PORT, SEG_D_PIN, (seg_value & 0x08) ? SEG_ACTIVE_HIGH : !SEG_ACTIVE_HIGH);
    HAL_GPIO_WritePin(SEG_PORT, SEG_E_PIN, (seg_value & 0x10) ? SEG_ACTIVE_HIGH : !SEG_ACTIVE_HIGH);
    HAL_GPIO_WritePin(SEG_PORT, SEG_F_PIN, (seg_value & 0x20) ? SEG_ACTIVE_HIGH : !SEG_ACTIVE_HIGH);
    HAL_GPIO_WritePin(SEG_PORT, SEG_G_PIN, (seg_value & 0x40) ? SEG_ACTIVE_HIGH : !SEG_ACTIVE_HIGH);

    if (is_left) {
        HAL_GPIO_WritePin(DIGIT_PORT, DIGIT_LEFT_PIN, DIGIT_ACTIVE_HIGH);
        HAL_GPIO_WritePin(DIGIT_PORT, DIGIT_RIGHT_PIN, !DIGIT_ACTIVE_HIGH);
    } else {
        HAL_GPIO_WritePin(DIGIT_PORT, DIGIT_LEFT_PIN, !DIGIT_ACTIVE_HIGH);
        HAL_GPIO_WritePin(DIGIT_PORT, DIGIT_RIGHT_PIN, DIGIT_ACTIVE_HIGH);
    }
}

int read_sht20_temperature()
{

    uint8_t cmd = 0xF3;
    uint8_t data[2];

    status = HAL_I2C_Master_Transmit(&hi2c1 , SHT20_I2C_ADDRESS,&cmd,1,100);
    if (status !=HAL_OK) return -1 ;

    for(int i=0;i<10;i++){

        HAL_DELAY(10);
        status = HAL_I2C_Master_Receive(&I2C_HANDLE, SHT20_I2C_ADDRESS, data, 2, 10);
        if (status == HAL_OK) break;
    }
    if (status != HAL_OK) return -1;

    uint16_t raw = (data[0]<<8)|data[1];
    raw &= ~0x0003; // RESETING two status bits 
    float temp = -46.85 + 175.72 * ((float)raw / 65536.0f);
    if (temp < 0) temp = 0;
    if (temp > 99) temp = 99;
    return (int)(temp + 0.5f); 
}

void uart_send_temp(int temp)
{
    char buffer[3];

    if (temp < 0 || temp > 99) {
        sprintf(buffer, "--");
    } else {
        sprintf(buf, "%02d", temp);
    }
    HAL_UART_Transmit(&UART_HANDLE, (uint8_t*)buffer, 2, 100);

}
int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_USART1_UART_Init();

    while (1) {
        int temp = read_sht20_temperature();
        if (temp < 0) {
            display_digit(10, 1); 
            display_digit(10, 0); 

            else {

                int tens = temp/10;
                int ones = temp%10;
                display_digit(tens,1);
                display_digit(ones,0);

            }

            uart_send_temp(temp);
            HAL_DELAY(1000);
        }