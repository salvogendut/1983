/* picotron.c - see picotron.h. */

#include "picotron.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "msx.h"
#include "rs232.h"

/* The 16550 divides a 1.8432 MHz clock by 16: one bit lasts
 * divisor / 115200 seconds. Line time is kept in units of 1/115200 of a
 * Z80 cycle, so a Z80 cycle is 115200 units and a character is
 * MSX_CPU_HZ * frame_bits * divisor units, with no rounding. */
#define UART_BIT_HZ 115200u

/* The host backend is polled at most this often (about 0.5 ms): its 4 KiB
 * rings outlast many polls even at 115200 bps. */
#define HOST_POLL_CYCLES 2000u

#define FAR_QUEUE 8192u   /* power of two */

typedef struct {
    u8 data[FAR_QUEUE];
    size_t head, count;
} FarQueue;

struct PicotronCard {
    bool connected;
    bool detached;          /* in-memory far end instead of the host */
    u8 base;
    PicotronFlow flow;
    U16550 uart;

#if RS232_HAVE_HOST_BACKEND
    Rs232 host;
    char host_name[80];
#endif
    unsigned poll_cycles;

    FarQueue far_in;        /* far end -> guest (detached mode) */
    FarQueue far_out;       /* guest -> far end (detached mode) */
    bool far_cts;

    bool tx_active;
    u8 tx_byte;
    u64 tx_left;
    bool rx_active;
    u8 rx_byte;
    u64 rx_left;

    bool led_rx;
    bool led_tx;
    PicotronStats stats;
};

static size_t queue_put(FarQueue *q, const u8 *data, size_t size) {
    size_t done = 0;

    while (done < size && q->count < FAR_QUEUE) {
        q->data[(q->head + q->count) & (FAR_QUEUE - 1u)] = data[done++];
        ++q->count;
    }
    return done;
}

static bool queue_get(FarQueue *q, u8 *value) {
    if (!q->count)
        return false;
    *value = q->data[q->head];
    q->head = (q->head + 1u) & (FAR_QUEUE - 1u);
    --q->count;
    return true;
}

#if RS232_HAVE_HOST_BACKEND
static bool host_attached(const PicotronCard *card) {
    return !card->detached && card->host.present;
}
#endif

/* Next byte the far end sends, if any. */
static bool far_next(PicotronCard *card, u8 *value) {
    if (card->detached)
        return queue_get(&card->far_in, value);
#if RS232_HAVE_HOST_BACKEND
    if (card->host.present)
        return rs232_rx_pop(&card->host, value);
#endif
    return false;
}

/* The far end receives a byte; when it has no room the byte is lost. */
static void far_take(PicotronCard *card, u8 value) {
    bool taken = false;

    if (card->detached) {
        taken = queue_put(&card->far_out, &value, 1) == 1;
    }
#if RS232_HAVE_HOST_BACKEND
    else if (card->host.present) {
        taken = rs232_tx_push(&card->host, value);
    }
#endif
    if (!taken)
        ++card->stats.dropped;
}

static u64 character_units(const U16550 *uart) {
    return (u64)MSX_CPU_HZ * u16550_frame_bits(uart) *
           u16550_divisor(uart);
}

static void line_reset(PicotronCard *card) {
    card->tx_active = false;
    card->tx_left = 0;
    card->rx_active = false;
    card->rx_left = 0;
    u16550_set_tx_busy(&card->uart, false);
}

static void update_inputs(PicotronCard *card) {
    bool cts = card->detached ? card->far_cts : true;

    u16550_set_inputs(&card->uart, cts, true, true, false);
}

PicotronCard *picotron_create(void) {
    PicotronCard *card = calloc(1, sizeof(*card));

    if (!card)
        return NULL;
    card->base = PICOTRON_UART_80;
    card->flow = PICOTRON_FLOW_NONE;
    card->far_cts = true;
#if RS232_HAVE_HOST_BACKEND
    card->host.pty_master = -1;
    card->host.tcp_listen = -1;
    card->host.tcp_client = -1;
#endif
    u16550_init(&card->uart);
    return card;
}

void picotron_destroy(PicotronCard *card) {
    if (!card)
        return;
    picotron_disconnect(card);
    free(card);
}

static void connect_common(PicotronCard *card) {
    card->connected = true;
    card->poll_cycles = 0;
    memset(&card->stats, 0, sizeof(card->stats));
    memset(&card->far_in, 0, sizeof(card->far_in));
    memset(&card->far_out, 0, sizeof(card->far_out));
    card->far_cts = true;
    u16550_init(&card->uart);
    update_inputs(card);
    line_reset(card);
}

bool picotron_connect(PicotronCard *card, const char *pty_link,
                      int tcp_port) {
    if (!card)
        return false;
    picotron_disconnect(card);
    card->detached = false;
    connect_common(card);
#if RS232_HAVE_HOST_BACKEND
    if (tcp_port > 0) {
        rs232_init(&card->host, true, "tcp", tcp_port, NULL);
        snprintf(card->host_name, sizeof(card->host_name),
                 "localhost:%d", tcp_port);
    } else {
        rs232_init(&card->host, true, "pty", 0, pty_link);
        snprintf(card->host_name, sizeof(card->host_name), "%s",
                 card->host.pty_link[0] ? card->host.pty_link
                                        : card->host.pty_slave);
    }
    if (!card->host.present)
        card->host_name[0] = '\0';
#else
    (void)pty_link;
    (void)tcp_port;
#endif
    return true;
}

void picotron_connect_detached(PicotronCard *card) {
    if (!card)
        return;
    picotron_disconnect(card);
    card->detached = true;
    connect_common(card);
}

void picotron_disconnect(PicotronCard *card) {
    if (!card)
        return;
#if RS232_HAVE_HOST_BACKEND
    if (!card->detached && (card->host.present ||
                            card->host.pty_master >= 0 ||
                            card->host.tcp_listen >= 0))
        rs232_shutdown(&card->host);
    card->host_name[0] = '\0';
#endif
    card->connected = false;
    card->detached = false;
    line_reset(card);
}

bool picotron_connected(const PicotronCard *card) {
    return card && card->connected;
}

bool picotron_set_uart_base(PicotronCard *card, u8 base) {
    if (!card || (base != PICOTRON_UART_80 && base != PICOTRON_UART_20))
        return false;
    card->base = base;
    return true;
}

u8 picotron_uart_base(const PicotronCard *card) {
    return card ? card->base : PICOTRON_UART_80;
}

void picotron_set_flow(PicotronCard *card, PicotronFlow flow) {
    if (card && (unsigned)flow < PICOTRON_FLOW_COUNT)
        card->flow = flow;
}

PicotronFlow picotron_flow(const PicotronCard *card) {
    return card ? card->flow : PICOTRON_FLOW_NONE;
}

static bool decodes(const PicotronCard *card, u16 port) {
    u8 low = (u8)port;

    return card && card->connected &&
           low >= card->base && low < card->base + 8u;
}

bool picotron_io_read(void *context, u16 port, u8 *value) {
    PicotronCard *card = context;

    if (!value || !decodes(card, port))
        return false;
    *value = u16550_read(&card->uart, (u8)port - card->base);
    return true;
}

bool picotron_io_write(void *context, u16 port, u8 value) {
    PicotronCard *card = context;

    if (!decodes(card, port))
        return false;
    u16550_write(&card->uart, (u8)port - card->base, value);
    return true;
}

void picotron_io_reset(void *context) {
    PicotronCard *card = context;

    if (!card)
        return;
    u16550_reset(&card->uart);
    update_inputs(card);
    line_reset(card);
}

static void advance_transmit(PicotronCard *card, u64 budget) {
    for (;;) {
        if (!card->tx_active) {
            if (!u16550_tx_pop(&card->uart, &card->tx_byte))
                break;   /* the line idles; idle time is not banked */
            card->tx_active = true;
            card->tx_left = character_units(&card->uart);
            u16550_set_tx_busy(&card->uart, true);
        }
        if (budget < card->tx_left) {
            card->tx_left -= budget;
            return;
        }
        budget -= card->tx_left;
        card->tx_active = false;
        far_take(card, card->tx_byte);
        ++card->stats.transmitted;
        card->led_tx = true;
    }
    u16550_set_tx_busy(&card->uart, false);
}

static void advance_receive(PicotronCard *card, u64 budget) {
    for (;;) {
        if (!card->rx_active) {
            /* In loopback the line input is disconnected. */
            if (u16550_loopback(&card->uart))
                return;
            if (card->flow == PICOTRON_FLOW_RTSCTS &&
                !u16550_rts(&card->uart))
                return;
            if (!far_next(card, &card->rx_byte))
                return;
            card->rx_active = true;
            card->rx_left = character_units(&card->uart);
        }
        if (budget < card->rx_left) {
            card->rx_left -= budget;
            return;
        }
        budget -= card->rx_left;
        card->rx_active = false;
        if (!u16550_rx_push(&card->uart, card->rx_byte))
            ++card->stats.overruns;
        ++card->stats.received;
        card->led_rx = true;
    }
}

void picotron_io_advance(void *context, unsigned cycles) {
    PicotronCard *card = context;
    u64 budget;

    if (!card || !card->connected || !cycles)
        return;
#if RS232_HAVE_HOST_BACKEND
    if (host_attached(card)) {
        card->poll_cycles += cycles;
        if (card->poll_cycles >= HOST_POLL_CYCLES) {
            card->poll_cycles = 0;
            rs232_poll(&card->host);
        }
    }
#endif
    budget = (u64)cycles * UART_BIT_HZ;
    advance_transmit(card, budget);
    advance_receive(card, budget);
}

bool picotron_take_rx_activity(PicotronCard *card) {
    bool active;

    if (!card)
        return false;
    active = card->led_rx;
    card->led_rx = false;
    return active;
}

bool picotron_take_tx_activity(PicotronCard *card) {
    bool active;

    if (!card)
        return false;
    active = card->led_tx;
    card->led_tx = false;
    return active;
}

const char *picotron_host_device(const PicotronCard *card) {
#if RS232_HAVE_HOST_BACKEND
    if (host_attached(card))
        return card->host_name;
#else
    (void)card;
#endif
    return "";
}

size_t picotron_far_write(PicotronCard *card, const u8 *data, size_t size) {
    if (!card || !card->detached || !data)
        return 0;
    return queue_put(&card->far_in, data, size);
}

size_t picotron_far_read(PicotronCard *card, u8 *data, size_t size) {
    size_t done = 0;

    if (!card || !card->detached || !data)
        return 0;
    while (done < size && queue_get(&card->far_out, &data[done]))
        ++done;
    return done;
}

void picotron_far_set_cts(PicotronCard *card, bool asserted) {
    if (!card)
        return;
    card->far_cts = asserted;
    update_inputs(card);
}

const U16550 *picotron_uart(const PicotronCard *card) {
    return card ? &card->uart : NULL;
}

PicotronStats picotron_stats(const PicotronCard *card) {
    PicotronStats none = { 0, 0, 0, 0 };

    return card ? card->stats : none;
}
