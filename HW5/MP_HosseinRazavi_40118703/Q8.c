#define QCAP 16

typedef struct {
    struct pbuf *q[QCAP];
    uint8_t head, tail, count;
    uint8_t priority; // 0 = low, 2 = high
} pbuf_queue_t;

static void q_push_drop_old(pbuf_queue_t *q, struct pbuf *p)
{
    pbuf_ref(p);

    if (q->count == QCAP) {
        struct pbuf *old = q->q[q->head];
        q->head = (q->head + 1) % QCAP;
        q->count--;
        pbuf_free(old);
    }

    q->q[q->tail] = p;
    q->tail = (q->tail + 1) % QCAP;
    q->count++;
}

static struct pbuf* q_pop(pbuf_queue_t *q)
{
    if (q->count == 0) return NULL;

    struct pbuf *p = q->q[q->head];
    q->head = (q->head + 1) % QCAP;
    q->count--;
    return p;
}
