/* kem_led.c - see kem_led.h.
 *
 * Buttons 1-8 have one GPIO per colour. Buttons 9-14 and the page buttons hang
 * off a 16-bit shift register. Pin map from the stock ipphone binary; every LED
 * was confirmed by eye on the hardware.
 */
#include "kem_led.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define GPIO_DIR "/sys/class/gpio"

enum {
    PIN_LED_ENABLE = 2,          /* held at 1 by the stock app; purpose unknown */
    PIN_CLOCK      = 129,
    PIN_SR_RESET   = 130,        /* held at 1; probably the register's reset */
    PIN_DATA       = 133,
    PIN_LATCH      = 139
};

#define DIRECT_BUTTONS 8
#define SHIFT_BITS     16

struct pin { int gpio; int inverted; };      /* inverted: 0 = lit, 1 = dark */

static const struct pin direct[DIRECT_BUTTONS][2] = {
    /*        red         green   */
    /* 1 */ {{112, 0}, {120, 0}},
    /* 2 */ {{111, 0}, {121, 0}},
    /* 3 */ {{  4, 0}, {  5, 0}},
    /* 4 */ {{113, 0}, { 33, 1}},
    /* 5 */ {{  6, 1}, { 35, 1}},
    /* 6 */ {{ 46, 0}, { 63, 0}},
    /* 7 */ {{108, 0}, {109, 0}},
    /* 8 */ {{ 72, 0}, {137, 0}},
};

/* Bit of the red LED for buttons 9..16; green is the next bit up.
 * Page 2 comes before page 1 in the register. */
static const int shift_red_bit[KEM_LED_COUNT - DIRECT_BUTTONS] = {
    0, 2, 4, 6, 8, 10, /* page 1 */ 14, /* page 2 */ 12
};

static int direct_fd[DIRECT_BUTTONS][2];
static int clock_fd, data_fd, latch_fd;
static int ready;
static kem_led_colour current[KEM_LED_COUNT];

static int write_file(const char *path, const char *text)
{
    size_t len = strlen(text);
    int saved, fd = open(path, O_WRONLY);
    ssize_t n;

    if (fd < 0)
        return -1;
    n = pwrite(fd, text, len, 0);
    saved = errno;
    close(fd);
    if (n != (ssize_t)len) {
        errno = n < 0 ? saved : EIO;
        return -1;
    }
    return 0;
}

static int set_level(int fd, int level)
{
    ssize_t n = pwrite(fd, level ? "1" : "0", 1, 0);

    if (n == 1)
        return 0;
    if (n >= 0)
        errno = EIO;
    return -1;
}

/* Export the pin if needed, make it an output, and return an open fd for its
 * value. A pin that has to be switched to output starts at `level`, so inverted
 * LEDs don't flash; one that is already an output is left as it is. */
static int open_output(int gpio, int level)
{
    char path[64], text[16];
    ssize_t n;
    int fd;

    snprintf(path, sizeof path, GPIO_DIR "/gpio%d/direction", gpio);
    if (access(path, F_OK) != 0) {
        snprintf(text, sizeof text, "%d", gpio);
        if (write_file(GPIO_DIR "/export", text) != 0)
            return -1;
    }

    fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;
    n = read(fd, text, sizeof text);
    close(fd);
    if (n < 3 || memcmp(text, "out", 3) != 0) {
        if (write_file(path, level ? "high" : "low") != 0)
            return -1;
    }

    snprintf(path, sizeof path, GPIO_DIR "/gpio%d/value", gpio);
    return open(path, O_WRONLY);
}

static int hold_high(int gpio)
{
    int rc, saved, fd = open_output(gpio, 1);

    if (fd < 0)
        return -1;
    rc = set_level(fd, 1);
    saved = errno;
    close(fd);
    errno = saved;
    return rc;
}

static int write_direct(int index, kem_led_colour colour)
{
    int c;

    for (c = 0; c < 2; c++) {
        int on = (colour >> c) & 1;
        if (set_level(direct_fd[index][c], on ^ direct[index][c].inverted) != 0)
            return -1;
    }
    return 0;
}

/* Highest bit first, one clock pulse per bit, then one latch pulse. */
static int write_shift(const kem_led_colour colours[KEM_LED_COUNT])
{
    unsigned word = 0;
    int i;

    for (i = DIRECT_BUTTONS; i < KEM_LED_COUNT; i++)
        word |= (unsigned)colours[i] << shift_red_bit[i - DIRECT_BUTTONS];

    for (i = SHIFT_BITS - 1; i >= 0; i--) {
        if (set_level(data_fd, (word >> i) & 1) != 0 ||
            set_level(clock_fd, 1) != 0 ||
            set_level(clock_fd, 0) != 0)
            return -1;
    }
    if (set_level(latch_fd, 1) != 0 || set_level(latch_fd, 0) != 0)
        return -1;
    return 0;
}

static int valid(kem_led_colour colour)
{
    return (unsigned)colour <= KEM_LED_AMBER;
}

/* `force` writes everything, even LEDs that already have the right colour. */
static int apply(const kem_led_colour colours[KEM_LED_COUNT], int force)
{
    int i, shift_changed = force;

    for (i = 0; i < DIRECT_BUTTONS; i++) {
        if (!force && colours[i] == current[i])
            continue;
        if (write_direct(i, colours[i]) != 0)
            return -1;
        current[i] = colours[i];
    }
    for (i = DIRECT_BUTTONS; i < KEM_LED_COUNT; i++)
        shift_changed |= colours[i] != current[i];
    if (shift_changed) {
        if (write_shift(colours) != 0)
            return -1;
        for (i = DIRECT_BUTTONS; i < KEM_LED_COUNT; i++)
            current[i] = colours[i];
    }
    return 0;
}

static void close_fd(int *fd)
{
    if (*fd >= 0)
        close(*fd);
    *fd = -1;
}

static void close_all(void)
{
    int i;

    for (i = 0; i < DIRECT_BUTTONS; i++) {
        close_fd(&direct_fd[i][0]);
        close_fd(&direct_fd[i][1]);
    }
    close_fd(&clock_fd);
    close_fd(&data_fd);
    close_fd(&latch_fd);
}

int kem_led_init(void)
{
    static const kem_led_colour dark[KEM_LED_COUNT];     /* all KEM_LED_OFF */
    int i, c, saved;

    if (ready)
        return 0;

    clock_fd = data_fd = latch_fd = -1;
    for (i = 0; i < DIRECT_BUTTONS; i++)
        direct_fd[i][0] = direct_fd[i][1] = -1;

    if (hold_high(PIN_LED_ENABLE) != 0)
        goto fail;
    for (i = 0; i < DIRECT_BUTTONS; i++) {
        for (c = 0; c < 2; c++) {
            const struct pin *p = &direct[i][c];
            direct_fd[i][c] = open_output(p->gpio, p->inverted);
            if (direct_fd[i][c] < 0)
                goto fail;
        }
    }
    if ((data_fd  = open_output(PIN_DATA, 0))  < 0 ||
        (clock_fd = open_output(PIN_CLOCK, 0)) < 0 ||
        (latch_fd = open_output(PIN_LATCH, 0)) < 0)
        goto fail;
    if (hold_high(PIN_SR_RESET) != 0)
        goto fail;
    /* Start from idle-low so the first pulse is a real rising edge. */
    if (set_level(clock_fd, 0) != 0 || set_level(latch_fd, 0) != 0)
        goto fail;
    /* The register can't be read back, so put everything in a known state. */
    if (apply(dark, 1) != 0)
        goto fail;

    ready = 1;
    return 0;

fail:
    saved = errno;
    close_all();
    errno = saved;
    return -1;
}

int kem_led_set_many(const kem_led_colour colours[KEM_LED_COUNT])
{
    int i;

    if (!ready) {
        errno = ENODEV;
        return -1;
    }
    for (i = 0; i < KEM_LED_COUNT; i++) {
        if (!valid(colours[i])) {
            errno = EINVAL;
            return -1;
        }
    }
    return apply(colours, 0);
}

int kem_led_set(int button, kem_led_colour colour)
{
    kem_led_colour next[KEM_LED_COUNT];

    if (button < 1 || button > KEM_LED_COUNT) {
        errno = EINVAL;
        return -1;
    }
    memcpy(next, current, sizeof next);
    next[button - 1] = colour;
    return kem_led_set_many(next);
}

int kem_led_set_all(kem_led_colour colour)
{
    kem_led_colour next[KEM_LED_COUNT];
    int i;

    for (i = 0; i < KEM_LED_COUNT; i++)
        next[i] = colour;
    return kem_led_set_many(next);
}

void kem_led_close(void)
{
    if (!ready)
        return;
    close_all();
    ready = 0;
}
