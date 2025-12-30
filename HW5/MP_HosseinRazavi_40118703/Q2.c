#include "lwip/udp.h"
#include "lwip/pbuf.h"
#include "lwip/ip_addr.h"

#define UDP_ECHO_PORT 7

static struct udp_pcb *g_pcb = NULL;

static void udp_echo_recv_cb(void *arg,
                             struct udp_pcb *pcb,
                             struct pbuf *p,
                             const ip_addr_t *addr,
                             u16_t port)
{
    LWIP_UNUSED_ARG(arg);

    if (p == NULL) {
        return;
    }

    // Echo back the received payload
    udp_sendto(pcb, p, addr, port);

    pbuf_free(p);
}

void udp_echo_server_init(void)
{
    g_pcb = udp_new();
    if (g_pcb == NULL) {
        return;
    }

    if (udp_bind(g_pcb, IP_ANY_TYPE, UDP_ECHO_PORT) != ERR_OK) {
        udp_remove(g_pcb);
        g_pcb = NULL;
        return;
    }

    udp_recv(g_pcb, udp_echo_recv_cb, NULL);
}
