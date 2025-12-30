#include "lwip/udp.h"
#include "lwip/pbuf.h"
#include <stdint.h>

#define MOTOR_PORT     5005
#define HEADER_BYTE    0xA5
#define RX_TIMEOUT_MS  200

static uint16_t g_last_seq = 0;
static uint32_t g_last_rx_tick = 0;

static uint8_t crc8(const uint8_t *data, uint16_t len)
{
    uint8_t crc = 0x00;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8; b++) {
            crc = (crc & 0x80) ? ((crc << 1) ^ 0x07) : (crc << 1);
        }
    }
    return crc;
}

static void motor_apply(uint16_t rpm, uint8_t dir, uint8_t duty)
{
    // TODO: set PWM and direction GPIO
}

static void motor_stop_and_alarm(void)
{
    // TODO: stop motor and turn on error LED
}

static void motor_recv_cb(void *arg, struct udp_pcb *pcb,
                          struct pbuf *p,
                          const ip_addr_t *addr, u16_t port)
{
    (void)arg; (void)pcb; (void)addr; (void)port;
    if (!p) return;

    if (p->len < 8) {
        pbuf_free(p);
        return;
    }

    uint8_t buf[16];
    pbuf_copy_partial(p, buf, 8, 0);
    pbuf_free(p);

    if (buf[0] != HEADER_BYTE) return;

    uint16_t seq = (buf[1] << 8) | buf[2];
    uint16_t rpm = (buf[3] << 8) | buf[4];
    uint8_t dir = buf[5];
    uint8_t duty = buf[6];
    uint8_t c = buf[7];

    if (crc8(buf, 7) != c) return;
    if (seq <= g_last_seq) return;

    g_last_seq = seq;
    motor_apply(rpm, dir, duty);
    g_last_rx_tick = HAL_GetTick();
}

void motor_udp_init(void)
{
    struct udp_pcb *pcb = udp_new();
    if (!pcb) return;

    if (udp_bind(pcb, IP_ANY_TYPE, MOTOR_PORT) != ERR_OK) {
        udp_remove(pcb);
        return;
    }

    udp_recv(pcb, motor_recv_cb, NULL);
}

void motor_timeout_poll(void)
{
    uint32_t now = HAL_GetTick();
    if ((now - g_last_rx_tick) > RX_TIMEOUT_MS) {
        motor_stop_and_alarm();
    }
}
