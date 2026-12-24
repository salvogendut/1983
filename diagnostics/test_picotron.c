/* test_picotron.c - PICOTRON/232/W MSX cartridge: the 16550 register model
 * at 80h/20h, bit-rate pacing of both directions, far-end RTS/CTS flow
 * control, loopback, reset, and (POSIX hosts) the PTY and TCP host links.
 */

#include "picotron.h"
#include "rs232.h"
#include "types.h"
#include "u16550.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

static void check(int cond, const char *what) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    } else {
        printf("ok:   %s\n", what);
    }
}

static u8 in(PicotronCard *card, u8 port) {
    u8 value = 0xff;

    (void)picotron_io_read(card, port, &value);
    return value;
}

static void out(PicotronCard *card, u8 port, u8 value) {
    (void)picotron_io_write(card, port, value);
}

/* 8N1 at 115200 / divisor: like a guest driver would set it. */
static void open_line(PicotronCard *card, u8 base, unsigned divisor) {
    out(card, base + U16550_LCR, 0x83);
    out(card, base + U16550_RBR, (u8)divisor);
    out(card, base + U16550_IER, (u8)(divisor >> 8));
    out(card, base + U16550_LCR, 0x03);
    out(card, base + U16550_IIR, 0x07);         /* FIFOs on, cleared */
    out(card, base + U16550_MCR, 0x0b);         /* DTR, RTS, OUT2 */
}

/* Z80 cycles for one 10-bit character at 115200 / divisor, rounded up. */
static unsigned char_cycles(unsigned divisor) {
    unsigned long long units = 3579545ull * 10u * divisor;

    return (unsigned)((units + 115199u) / 115200u);
}

static void test_registers(void) {
    PicotronCard *card = picotron_create();
    u8 value;

    check(card != NULL, "card creates");
    check(!picotron_io_read(card, 0x87, &value),
          "a disconnected card decodes no ports");

    picotron_connect_detached(card);
    check(picotron_connected(card), "card connects without a host link");
    check(picotron_uart_base(card) == 0x80, "UART defaults to 80h");

    out(card, 0x87, 0x5a);
    check(in(card, 0x87) == 0x5a, "scratch register keeps 5Ah");
    out(card, 0x87, 0xa5);
    check(in(card, 0x87) == 0xa5, "scratch register keeps A5h");
    check(!picotron_io_read(card, 0x88, &value) &&
          !picotron_io_read(card, 0x7f, &value),
          "only 80h-87h are decoded");

    check(in(card, 0x83) == 0x03, "LCR resets to 8N1");
    check(in(card, 0x81) == 0x00, "IER resets to zero");
    check(in(card, 0x82) == 0x01, "IIR: nothing pending, FIFOs off");
    check(in(card, 0x84) == 0x00, "MCR resets to zero");
    check(in(card, 0x85) == (U16550_LSR_THRE | U16550_LSR_TEMT),
          "LSR: transmitter empty, no data");
    check(in(card, 0x86) == 0xb0, "MSR: CTS, DSR and DCD asserted");

    out(card, 0x83, 0x83);
    check(in(card, 0x80) == 12 && in(card, 0x81) == 0,
          "divisor latch resets to 12 (9600 bps)");
    out(card, 0x80, 0x01);
    out(card, 0x81, 0x00);
    check(in(card, 0x80) == 0x01, "DLL reads back with DLAB set");
    out(card, 0x83, 0x03);
    check(u16550_divisor(picotron_uart(card)) == 1,
          "divisor 1 selects 115200 bps");
    out(card, 0x82, 0x07);
    check(in(card, 0x82) == 0xc1, "IIR reports FIFOs enabled");

    check(picotron_set_uart_base(card, 0x20), "UART moves to 20h");
    check(!picotron_io_read(card, 0x87, &value),
          "80h-87h are free after the move");
    out(card, 0x27, 0x3c);
    check(in(card, 0x27) == 0x3c, "scratch register answers at 27h");
    check(!picotron_set_uart_base(card, 0x30),
          "bases other than 80h and 20h are refused");

    picotron_disconnect(card);
    check(!picotron_io_read(card, 0x27, &value),
          "disconnecting frees the ports");
    picotron_destroy(card);
}

static void test_transmit_timing(void) {
    PicotronCard *card = picotron_create();
    unsigned cycles = char_cycles(12);   /* 9600 bps */
    u8 buffer[8];
    size_t got;

    picotron_connect_detached(card);
    open_line(card, 0x80, 12);
    out(card, 0x80, 'A');
    out(card, 0x80, 'B');
    check(!(in(card, 0x85) & U16550_LSR_TEMT),
          "TEMT clears once a byte is queued");
    picotron_io_advance(card, cycles - 30);
    check(picotron_far_read(card, buffer, sizeof(buffer)) == 0,
          "a 9600 bps character is not out before its 10 bits");
    picotron_io_advance(card, 40);
    got = picotron_far_read(card, buffer, sizeof(buffer));
    check(got == 1 && buffer[0] == 'A', "first character arrives on time");
    check(!(in(card, 0x85) & U16550_LSR_TEMT),
          "TEMT stays clear while the second shifts out");
    picotron_io_advance(card, cycles);
    got = picotron_far_read(card, buffer, sizeof(buffer));
    check(got == 1 && buffer[0] == 'B', "second character follows");
    check(in(card, 0x85) & U16550_LSR_TEMT, "TEMT sets when the line idles");
    check(picotron_take_tx_activity(card) &&
          !picotron_take_tx_activity(card),
          "transmit activity is reported once");

    /* THRE means 16 bytes of room in the 4 KiB FIFO. */
    for (unsigned i = 0; i < U16550_FIFO - U16550_THR_ROOM; ++i)
        out(card, 0x80, (u8)i);
    check(in(card, 0x85) & U16550_LSR_THRE, "THRE holds with 16 bytes free");
    out(card, 0x80, 0xee);
    check(!(in(card, 0x85) & U16550_LSR_THRE),
          "THRE clears below 16 bytes free");
    picotron_destroy(card);
}

static void test_receive_timing(void) {
    PicotronCard *card = picotron_create();
    unsigned cycles = char_cycles(1);    /* 115200 bps */
    char text[6] = { 0 };

    picotron_connect_detached(card);
    open_line(card, 0x80, 1);
    check(picotron_far_write(card, (const u8 *)"HELLO", 5) == 5,
          "far end queues five bytes");
    picotron_io_advance(card, cycles - 10);
    check(!(in(card, 0x85) & U16550_LSR_DR),
          "no data before the first character completes");
    picotron_io_advance(card, 20);
    check(in(card, 0x85) & U16550_LSR_DR, "data ready after one character");
    text[0] = (char)in(card, 0x80);
    check(!(in(card, 0x85) & U16550_LSR_DR), "reading RBR empties the FIFO");
    picotron_io_advance(card, cycles * 4 + 10);
    for (int i = 1; i < 5; ++i)
        text[i] = (char)in(card, 0x80);
    check(strcmp(text, "HELLO") == 0, "five characters arrive in order");
    check(picotron_take_rx_activity(card), "receive activity is reported");

    /* An idle line does not bank time: a late byte still takes a full
     * character. */
    picotron_io_advance(card, 100000);
    picotron_far_write(card, (const u8 *)"!", 1);
    picotron_io_advance(card, cycles - 10);
    check(!(in(card, 0x85) & U16550_LSR_DR), "idle time is not banked");
    picotron_io_advance(card, 20);
    check(in(card, 0x80) == '!', "late byte arrives one character later");
    picotron_destroy(card);
}

static void test_overrun(void) {
    PicotronCard *card = picotron_create();
    static u8 flood[U16550_FIFO + 8];
    u8 lsr;

    memset(flood, 'x', sizeof(flood));
    picotron_connect_detached(card);
    open_line(card, 0x80, 1);
    picotron_far_write(card, flood, sizeof(flood));
    picotron_io_advance(card, char_cycles(1) * (U16550_FIFO + 8));
    check(u16550_rx_count(picotron_uart(card)) == U16550_FIFO,
          "receive FIFO holds 4 KiB");
    lsr = in(card, 0x85);
    check((lsr & U16550_LSR_OE) && (lsr & U16550_LSR_FIFOERR),
          "overrun is reported");
    check(!(in(card, 0x85) & U16550_LSR_OE), "reading LSR clears OE");
    out(card, 0x82, 0x03);
    check(!(in(card, 0x85) & U16550_LSR_DR), "FCR clears the receive FIFO");
    picotron_destroy(card);
}

static void test_flow_control(void) {
    PicotronCard *card = picotron_create();
    unsigned cycles = char_cycles(1);

    picotron_connect_detached(card);
    open_line(card, 0x80, 1);
    picotron_set_flow(card, PICOTRON_FLOW_RTSCTS);
    out(card, 0x84, 0x09);                      /* RTS off */
    picotron_far_write(card, (const u8 *)"AB", 2);
    picotron_io_advance(card, cycles * 10);
    check(!(in(card, 0x85) & U16550_LSR_DR),
          "an RTS/CTS far end waits while RTS is off");
    out(card, 0x84, 0x0b);                      /* RTS on */
    picotron_io_advance(card, cycles * 2 + 10);
    check(in(card, 0x80) == 'A' && in(card, 0x80) == 'B',
          "it sends once RTS is on again");

    picotron_set_flow(card, PICOTRON_FLOW_NONE);
    out(card, 0x84, 0x00);
    picotron_far_write(card, (const u8 *)"C", 1);
    picotron_io_advance(card, cycles + 10);
    check(in(card, 0x80) == 'C', "a far end without flow control ignores RTS");

    picotron_far_set_cts(card, false);
    check((in(card, 0x86) & 0x11) == 0x01,
          "CTS off shows in MSR with its delta bit");
    check((in(card, 0x86) & 0x01) == 0, "reading MSR clears the delta");
    picotron_far_set_cts(card, true);
    check(in(card, 0x86) & 0x10, "CTS on again");
    picotron_destroy(card);
}

static void test_loopback_and_reset(void) {
    PicotronCard *card = picotron_create();
    u8 buffer[4];

    picotron_connect_detached(card);
    open_line(card, 0x80, 1);
    out(card, 0x84, 0x1b);                      /* loop, DTR, RTS, OUT2 */
    check((in(card, 0x86) & 0xf0) == 0xb0,
          "loopback maps RTS, DTR and OUT2 to CTS, DSR and DCD");
    out(card, 0x80, 'L');
    check(in(card, 0x80) == 'L', "loopback returns the byte");
    picotron_far_write(card, (const u8 *)"Z", 1);
    picotron_io_advance(card, char_cycles(1) * 4);
    check(picotron_far_read(card, buffer, sizeof(buffer)) == 0 &&
          !(in(card, 0x85) & U16550_LSR_DR),
          "loopback disconnects the line");

    out(card, 0x87, 0x42);
    picotron_io_reset(card);
    check(in(card, 0x87) == 0 && in(card, 0x83) == 0x03 &&
          in(card, 0x84) == 0,
          "machine reset restores the registers");
    check(picotron_connected(card), "reset keeps the card connected");
    picotron_io_advance(card, char_cycles(12) + 10);
    check(in(card, 0x80) == 'Z', "bytes waiting at the far end survive reset");
    picotron_destroy(card);
}

#if RS232_HAVE_HOST_BACKEND
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

/* Advance the card for `cycles`, in instruction-sized steps. */
static void run(PicotronCard *card, unsigned cycles) {
    while (cycles) {
        unsigned step = cycles < 500 ? cycles : 500;

        picotron_io_advance(card, step);
        cycles -= step;
    }
}

static void test_pty_link(void) {
    PicotronCard *card = picotron_create();
    char link[64];
    char text[8] = { 0 };
    int fd;
    ssize_t n;

    snprintf(link, sizeof(link), "/tmp/1983-picotron-test-%ld",
             (long)getpid());
    picotron_connect(card, link, 0);
    check(strcmp(picotron_host_device(card), link) == 0,
          "PTY alias is reported as the host link");
    fd = open(link, O_RDWR | O_NOCTTY | O_NONBLOCK);
    check(fd >= 0, "host opens the PTY alias");
    if (fd < 0) {
        picotron_destroy(card);
        return;
    }
    open_line(card, 0x80, 1);
    check(write(fd, "pty", 3) == 3, "host writes to the PTY");
    run(card, 20000);
    for (int i = 0; i < 3 && (in(card, 0x85) & U16550_LSR_DR); ++i)
        text[i] = (char)in(card, 0x80);
    check(strcmp(text, "pty") == 0, "guest receives what the host wrote");

    out(card, 0x80, 'O');
    out(card, 0x80, 'K');
    run(card, 20000);
    memset(text, 0, sizeof(text));
    n = read(fd, text, sizeof(text) - 1);
    check(n == 2 && strcmp(text, "OK") == 0,
          "host reads what the guest transmitted");
    close(fd);
    picotron_disconnect(card);
    check(access(link, F_OK) != 0, "disconnecting removes the alias");
    picotron_destroy(card);
}

static int tcp_client(int port) {
    struct sockaddr_in address;
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0)
        return -1;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons((unsigned short)port);
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static void test_tcp_link(void) {
    PicotronCard *card = picotron_create();
    int port = 41000 + (int)(getpid() % 2000);
    char name[32];
    char text[8];
    int fd;

    picotron_connect(card, NULL, port);
    snprintf(name, sizeof(name), "localhost:%d", port);
    check(strcmp(picotron_host_device(card), name) == 0,
          "TCP link is reported as localhost:PORT");
    open_line(card, 0x80, 1);

    for (int round = 0; round < 2; ++round) {
        fd = tcp_client(port);
        check(fd >= 0, round ? "a second client connects after the first"
                             : "a TCP client connects");
        if (fd < 0)
            break;
        run(card, 4000);                    /* accept */
        check(write(fd, "tcp", 3) == 3, "client sends");
        run(card, 20000);
        memset(text, 0, sizeof(text));
        for (int i = 0; i < 3 && (in(card, 0x85) & U16550_LSR_DR); ++i)
            text[i] = (char)in(card, 0x80);
        check(strcmp(text, "tcp") == 0, "guest receives over TCP");
        out(card, 0x80, (u8)('0' + round));
        run(card, 20000);
        memset(text, 0, sizeof(text));
        check(read(fd, text, sizeof(text)) == 1 && text[0] == '0' + round,
              "client receives the guest's byte");
        close(fd);
        run(card, 4000);                    /* notice the hang-up */
    }
    picotron_destroy(card);
}
#endif

int main(void) {
    test_registers();
    test_transmit_timing();
    test_receive_timing();
    test_overrun();
    test_flow_control();
    test_loopback_and_reset();
#if RS232_HAVE_HOST_BACKEND
    test_pty_link();
    test_tcp_link();
#else
    printf("skip: host links unavailable on this platform\n");
#endif
    if (failures) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    printf("all PICOTRON checks passed\n");
    return 0;
}
