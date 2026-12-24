/* u16550 - host-independent 16550A UART register model.
 *
 * The eight registers at base+0..7 behave like a 16550A on a 1.8432 MHz
 * clock (divisor = 115200 / bit rate), as the PICOTRON/232/W MSX cartridge
 * and the msx-ram-serial card present them. As on that cartridge, both
 * FIFOs hold 4 KiB rather than the chip's 16 bytes, and THRE means "at
 * least 16 bytes of room", so drivers written for a real 16550A see the
 * register behaviour they expect. There is no interrupt line: IIR reports
 * pending conditions for drivers that poll it.
 *
 * This file only models registers and FIFOs. The line side (bit timing,
 * the far end, modem inputs) belongs to the device that owns the UART:
 * it pops transmitted bytes, pushes received ones and sets CTS/DSR/DCD/RI.
 */
#pragma once

#include "types.h"

#include <stdbool.h>
#include <stddef.h>

#define U16550_FIFO      4096u   /* power of two */
#define U16550_THR_ROOM  16u     /* THRE: one 16550A FIFO's worth of room */

enum {
    U16550_RBR = 0,   /* read: receive buffer; write: THR. DLL with DLAB */
    U16550_IER = 1,   /* interrupt enable; DLM with DLAB */
    U16550_IIR = 2,   /* read: interrupt identification; write: FCR */
    U16550_LCR = 3,
    U16550_MCR = 4,
    U16550_LSR = 5,
    U16550_MSR = 6,
    U16550_SCR = 7,
};

enum {
    U16550_LSR_DR      = 0x01,
    U16550_LSR_OE      = 0x02,
    U16550_LSR_PE      = 0x04,
    U16550_LSR_FE      = 0x08,
    U16550_LSR_BI      = 0x10,
    U16550_LSR_THRE    = 0x20,
    U16550_LSR_TEMT    = 0x40,
    U16550_LSR_FIFOERR = 0x80,
};

enum {
    U16550_MCR_DTR  = 0x01,
    U16550_MCR_RTS  = 0x02,
    U16550_MCR_OUT1 = 0x04,
    U16550_MCR_OUT2 = 0x08,
    U16550_MCR_LOOP = 0x10,
};

typedef struct {
    u8 ier, lcr, mcr, scr, dll, dlm, fcr;
    u8 lsr_err;        /* OE PE FE BI, cleared by reading LSR */
    u8 msr_delta;      /* DCTS DDSR TERI DDCD, cleared by reading MSR */
    u8 msr_in;         /* modem inputs as MSR bits 4-7 */
    bool cts, dsr, ri, dcd;   /* line inputs, true = asserted */
    bool thre_pending; /* THRE interrupt condition, visible in IIR */
    bool tx_busy;      /* line side: a character is being shifted out */

    u8 rx[U16550_FIFO];
    size_t rx_head, rx_count;
    u8 tx[U16550_FIFO];
    size_t tx_head, tx_count;
} U16550;

/* Power-on state: 9600 bps (divisor 12), 8N1, FIFOs empty, inputs
 * asserted. */
void u16550_init(U16550 *u);
/* Master reset: registers and FIFOs; the line inputs are kept. */
void u16550_reset(U16550 *u);

/* CPU side. `reg` is the offset from the base port, 0 through 7. A read
 * applies its side effects (popping RBR, clearing LSR errors or MSR
 * deltas); u16550_peek() returns the same value without them. */
u8   u16550_read(U16550 *u, unsigned reg);
u8   u16550_peek(const U16550 *u, unsigned reg);
void u16550_write(U16550 *u, unsigned reg, u8 value);

/* Line side. */
bool u16550_tx_pop(U16550 *u, u8 *value);     /* next byte to shift out */
size_t u16550_tx_count(const U16550 *u);
void u16550_set_tx_busy(U16550 *u, bool busy);
bool u16550_rx_push(U16550 *u, u8 value);     /* false and OE when full */
size_t u16550_rx_count(const U16550 *u);
void u16550_set_inputs(U16550 *u, bool cts, bool dsr, bool dcd, bool ri);

bool u16550_dtr(const U16550 *u);
bool u16550_rts(const U16550 *u);
bool u16550_loopback(const U16550 *u);
unsigned u16550_divisor(const U16550 *u);     /* 0 is treated as 65536 */
/* Bits per character on the line: start, data, parity and stop. */
unsigned u16550_frame_bits(const U16550 *u);
