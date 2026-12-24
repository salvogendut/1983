/* u16550.c - see u16550.h. Register behaviour follows the National
 * Semiconductor/TI PC16550D data sheet. */

#include "u16550.h"

#include <string.h>

#define FIFO_MASK (U16550_FIFO - 1u)
#define DLAB(u) (((u)->lcr & 0x80) != 0)

static void fifo_clear_rx(U16550 *u) {
    u->rx_head = 0;
    u->rx_count = 0;
}

static void fifo_clear_tx(U16550 *u) {
    u->tx_head = 0;
    u->tx_count = 0;
}

static bool rx_put(U16550 *u, u8 value) {
    if (u->rx_count == U16550_FIFO) {
        u->lsr_err |= U16550_LSR_OE;
        return false;
    }
    u->rx[(u->rx_head + u->rx_count) & FIFO_MASK] = value;
    ++u->rx_count;
    return true;
}

static u8 rx_front(const U16550 *u) {
    return u->rx_count ? u->rx[u->rx_head] : 0;
}

static void rx_drop(U16550 *u) {
    if (!u->rx_count)
        return;
    u->rx_head = (u->rx_head + 1u) & FIFO_MASK;
    --u->rx_count;
}

static size_t tx_room(const U16550 *u) {
    return U16550_FIFO - u->tx_count;
}

/* MSR bits 4-7: CTS, DSR, RI, DCD. In loopback, RTS, DTR, OUT1 and OUT2
 * drive them instead of the line. */
static u8 modem_inputs(const U16550 *u) {
    if (u->mcr & U16550_MCR_LOOP) {
        return (u8)(((u->mcr & U16550_MCR_RTS) ? 0x10 : 0) |
                    ((u->mcr & U16550_MCR_DTR) ? 0x20 : 0) |
                    ((u->mcr & U16550_MCR_OUT1) ? 0x40 : 0) |
                    ((u->mcr & U16550_MCR_OUT2) ? 0x80 : 0));
    }
    return (u8)((u->cts ? 0x10 : 0) | (u->dsr ? 0x20 : 0) |
                (u->ri ? 0x40 : 0) | (u->dcd ? 0x80 : 0));
}

static void update_inputs(U16550 *u) {
    u8 now = modem_inputs(u);
    u8 old = u->msr_in;
    u8 delta = 0;

    if ((now ^ old) & 0x10) delta |= 0x01;          /* DCTS */
    if ((now ^ old) & 0x20) delta |= 0x02;          /* DDSR */
    if ((old & 0x40) && !(now & 0x40)) delta |= 0x04; /* TERI */
    if ((now ^ old) & 0x80) delta |= 0x08;          /* DDCD */
    u->msr_delta |= delta;
    u->msr_in = now;
}

static u8 line_status(const U16550 *u) {
    u8 value = u->lsr_err;

    if (u->rx_count)
        value |= U16550_LSR_DR;
    if (tx_room(u) >= U16550_THR_ROOM)
        value |= U16550_LSR_THRE;
    if (!u->tx_count && !u->tx_busy)
        value |= U16550_LSR_TEMT;
    if ((u->fcr & 0x01) && (u->lsr_err & 0x1e))
        value |= U16550_LSR_FIFOERR;
    return value;
}

static u8 interrupt_id(const U16550 *u) {
    u8 fifo = (u->fcr & 0x01) ? 0xc0 : 0;

    if ((u->ier & 0x04) && (u->lsr_err & 0x1e))
        return fifo | 0x06;
    if ((u->ier & 0x01) && u->rx_count)
        return fifo | 0x04;
    if ((u->ier & 0x02) && u->thre_pending)
        return fifo | 0x02;
    if ((u->ier & 0x08) && (u->msr_delta & 0x0f))
        return fifo | 0x00;
    return fifo | 0x01;
}

void u16550_reset(U16550 *u) {
    u->ier = 0;
    u->lcr = 0x03;
    u->mcr = 0;
    u->scr = 0;
    u->fcr = 0;
    u->dll = 12;
    u->dlm = 0;
    u->lsr_err = 0;
    u->thre_pending = false;
    u->tx_busy = false;
    fifo_clear_rx(u);
    fifo_clear_tx(u);
    u->msr_in = modem_inputs(u);
    u->msr_delta = 0;
}

void u16550_init(U16550 *u) {
    memset(u, 0, sizeof(*u));
    u->cts = true;
    u->dsr = true;
    u->dcd = true;
    u->ri = false;
    u16550_reset(u);
}

u8 u16550_peek(const U16550 *u, unsigned reg) {
    switch (reg & 7u) {
        case U16550_RBR:
            return DLAB(u) ? u->dll : rx_front(u);
        case U16550_IER:
            return DLAB(u) ? u->dlm : (u8)(u->ier & 0x0f);
        case U16550_IIR:
            return interrupt_id(u);
        case U16550_LCR:
            return u->lcr;
        case U16550_MCR:
            return (u8)(u->mcr & 0x1f);
        case U16550_LSR:
            return line_status(u);
        case U16550_MSR:
            return (u8)(u->msr_in | u->msr_delta);
        default:
            return u->scr;
    }
}

u8 u16550_read(U16550 *u, unsigned reg) {
    u8 value = u16550_peek(u, reg);

    switch (reg & 7u) {
        case U16550_RBR:
            if (!DLAB(u))
                rx_drop(u);
            break;
        case U16550_IIR:
            if ((value & 0x0f) == 0x02)
                u->thre_pending = false;
            break;
        case U16550_LSR:
            u->lsr_err = 0;
            break;
        case U16550_MSR:
            u->msr_delta = 0;
            break;
        default:
            break;
    }
    return value;
}

void u16550_write(U16550 *u, unsigned reg, u8 value) {
    switch (reg & 7u) {
        case U16550_RBR:
            if (DLAB(u)) {
                u->dll = value;
                break;
            }
            u->thre_pending = false;
            if (u->mcr & U16550_MCR_LOOP) {
                (void)rx_put(u, value);
            } else if (tx_room(u)) {
                u->tx[(u->tx_head + u->tx_count) & FIFO_MASK] = value;
                ++u->tx_count;
            }
            /* A full transmit FIFO drops the byte, as the chip does. */
            break;
        case U16550_IER:
            if (DLAB(u)) {
                u->dlm = value;
                break;
            }
            if (!(u->ier & 0x02) && (value & 0x02) &&
                tx_room(u) >= U16550_THR_ROOM)
                u->thre_pending = true;
            u->ier = value & 0x0f;
            break;
        case U16550_IIR: /* FCR */
            u->fcr = value & 0xc9;
            if (value & 0x02)
                fifo_clear_rx(u);
            if (value & 0x04)
                fifo_clear_tx(u);
            break;
        case U16550_LCR:
            u->lcr = value;
            break;
        case U16550_MCR:
            u->mcr = value & 0x1f;
            update_inputs(u);
            break;
        case U16550_SCR:
            u->scr = value;
            break;
        default:
            break;  /* LSR and MSR writes are for factory test only */
    }
}

bool u16550_tx_pop(U16550 *u, u8 *value) {
    if (!u->tx_count)
        return false;
    *value = u->tx[u->tx_head];
    u->tx_head = (u->tx_head + 1u) & FIFO_MASK;
    --u->tx_count;
    if (!u->tx_count && (u->ier & 0x02))
        u->thre_pending = true;
    return true;
}

size_t u16550_tx_count(const U16550 *u) {
    return u->tx_count;
}

void u16550_set_tx_busy(U16550 *u, bool busy) {
    u->tx_busy = busy;
}

bool u16550_rx_push(U16550 *u, u8 value) {
    return rx_put(u, value);
}

size_t u16550_rx_count(const U16550 *u) {
    return u->rx_count;
}

void u16550_set_inputs(U16550 *u, bool cts, bool dsr, bool dcd, bool ri) {
    u->cts = cts;
    u->dsr = dsr;
    u->dcd = dcd;
    u->ri = ri;
    update_inputs(u);
}

bool u16550_dtr(const U16550 *u) {
    return (u->mcr & U16550_MCR_DTR) && !(u->mcr & U16550_MCR_LOOP);
}

bool u16550_rts(const U16550 *u) {
    return (u->mcr & U16550_MCR_RTS) && !(u->mcr & U16550_MCR_LOOP);
}

bool u16550_loopback(const U16550 *u) {
    return (u->mcr & U16550_MCR_LOOP) != 0;
}

unsigned u16550_divisor(const U16550 *u) {
    unsigned divisor = ((unsigned)u->dlm << 8) | u->dll;

    return divisor ? divisor : 65536u;
}

unsigned u16550_frame_bits(const U16550 *u) {
    unsigned data = 5u + (u->lcr & 0x03u);
    unsigned parity = (u->lcr & 0x08) ? 1u : 0u;
    unsigned stop = (u->lcr & 0x04) ? 2u : 1u;

    /* 1.5 stop bits with five data bits round up to two. */
    return 1u + data + parity + stop;
}
