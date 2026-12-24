/* picotron - the PICOTRON/232/W MSX cartridge's DB9 serial port.
 *
 * The cartridge presents its DB9 as a 16550A at I/O ports 80h-87h, or at
 * 20h-27h on machines whose MSX-standard RS-232C already uses 80h. This
 * device couples the register model in u16550.c to a "line": characters
 * leave and arrive at the bit rate the guest programs, and the far end of
 * the line is the host. Like the RS-232C interface, the far end is a
 * pseudo-terminal with a stable alias (default /tmp/1983-picotron) or a
 * TCP listener on localhost.
 *
 * The far end never holds the line: a byte it cannot take is lost, as on a
 * real cable. With far-end flow control set to RTS/CTS it stops sending
 * while the guest holds RTS off. It always asserts CTS, DSR and DCD (the
 * cartridge reports DSR and DCD asserted because the DB9 does not wire
 * them).
 *
 * The cartridge's Wi-Fi side (the ESP UNAPI ports 06h/07h and F2h) is not
 * modelled; network software runs on the TCP/IP UNAPI bridge instead.
 */
#pragma once

#include "types.h"
#include "u16550.h"

#include <stdbool.h>
#include <stddef.h>

#define PICOTRON_UART_80 0x80
#define PICOTRON_UART_20 0x20
#define PICOTRON_DEFAULT_LINK "/tmp/1983-picotron"

typedef enum {
    PICOTRON_FLOW_NONE = 0,   /* the far end ignores RTS */
    PICOTRON_FLOW_RTSCTS,     /* the far end waits while RTS is off */
    PICOTRON_FLOW_COUNT
} PicotronFlow;

typedef struct PicotronCard PicotronCard;

PicotronCard *picotron_create(void);
void picotron_destroy(PicotronCard *card);

/* Connect the card with its host link: a PTY aliased at `pty_link` (NULL
 * or empty for no alias), or a localhost TCP listener when tcp_port > 0.
 * Returns false only when the card cannot be connected at all; a failed
 * host link leaves the card connected with no far end attached, which
 * picotron_host_device() reports as an empty string. */
bool picotron_connect(PicotronCard *card, const char *pty_link,
                      int tcp_port);
/* Connect with the in-memory far end used by tests (no host I/O). */
void picotron_connect_detached(PicotronCard *card);
void picotron_disconnect(PicotronCard *card);
bool picotron_connected(const PicotronCard *card);

/* Takes effect immediately; only 80h and 20h are accepted. */
bool picotron_set_uart_base(PicotronCard *card, u8 base);
u8   picotron_uart_base(const PicotronCard *card);
void picotron_set_flow(PicotronCard *card, PicotronFlow flow);
PicotronFlow picotron_flow(const PicotronCard *card);

/* MsxMachine optional-I/O callbacks (context = PicotronCard *). */
bool picotron_io_read(void *context, u16 port, u8 *value);
bool picotron_io_write(void *context, u16 port, u8 value);
void picotron_io_reset(void *context);
void picotron_io_advance(void *context, unsigned cycles);

/* Activity for the RS-232 status LED. */
bool picotron_take_rx_activity(PicotronCard *card);
bool picotron_take_tx_activity(PicotronCard *card);

/* Host-side link for the overlay: the PTY alias or node, or
 * "localhost:PORT". Empty when no host link is attached. */
const char *picotron_host_device(const PicotronCard *card);

/* The in-memory far end (picotron_connect_detached): queue bytes for the
 * guest to receive, collect bytes the guest transmitted, and drive CTS. */
size_t picotron_far_write(PicotronCard *card, const u8 *data, size_t size);
size_t picotron_far_read(PicotronCard *card, u8 *data, size_t size);
void   picotron_far_set_cts(PicotronCard *card, bool asserted);

/* Register state and line counters, for diagnostics. */
typedef struct {
    unsigned long long received;    /* characters completed on RX */
    unsigned long long transmitted; /* characters completed on TX */
    unsigned long long overruns;    /* received with the FIFO full */
    unsigned long long dropped;     /* transmitted the far end missed */
} PicotronStats;

const U16550 *picotron_uart(const PicotronCard *card);
PicotronStats picotron_stats(const PicotronCard *card);
