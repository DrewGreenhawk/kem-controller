/* ledctl - set KEM button LEDs from the shell.
 *
 *   ledctl 4 amber 9 red page1 green    set these, all others off
 *   ledctl off                          all off
 *   ledctl walk                         each button red, green, amber in turn
 *   ledctl twinkle                      all lit, changing colour at random, until
 *                                       killed (SIGTERM/SIGINT); then all off
 *   swarm2_led N KEYMAP | ledctl swarm [KEYMAP]     (KEYMAP is ignored)
 *                                       all green; a mispress strobes them all red
 */
#include "kem_led.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t stop;

static const char *const names[] = { "off", "red", "green", "amber" };

static int parse_button(const char *s)
{
    char *end;
    long n;

    if (strcmp(s, "page1") == 0) return KEM_LED_PAGE1;
    if (strcmp(s, "page2") == 0) return KEM_LED_PAGE2;
    n = strtol(s, &end, 10);
    return (*s && !*end && n >= 1 && n <= 14) ? (int)n : -1;
}

static int parse_colour(const char *s)
{
    int i;

    for (i = 0; i < 4; i++)
        if (strcmp(s, names[i]) == 0)
            return i;
    return -1;
}

static int walk(void)
{
    int b, c;

    for (b = 1; b <= KEM_LED_COUNT && !stop; b++) {
        for (c = KEM_LED_RED; c <= KEM_LED_AMBER; c++) {
            if (b <= 14)
                printf("button %d %s\n", b, names[c]);
            else
                printf("page%d %s\n", b - 14, names[c]);
            fflush(stdout);
            if (kem_led_set(b, (kem_led_colour)c) != 0)
                return -1;
            usleep(400000);
        }
        if (kem_led_set(b, KEM_LED_OFF) != 0)
            return -1;
    }
    return 0;
}

/* Each LED keeps its colour for a random 200-1200 ms, then switches to one of
 * the other two. LEDs are never off. */
#define TICK_MS 50

static void on_signal(int sig)
{
    (void)sig;
    stop = 1;
}

static unsigned rng_state;

static unsigned rng(unsigned n)          /* 0..n-1, xorshift32 */
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return (rng_state >> 8) % n;
}

static void rng_seed(void)
{
    /* The KEM's clock restarts at 1970 on every boot, so don't rely on it. */
    int fd = open("/dev/urandom", O_RDONLY);

    if (fd < 0 || read(fd, &rng_state, sizeof rng_state) != (ssize_t)sizeof rng_state)
        rng_state = (unsigned)time(NULL) ^ ((unsigned)getpid() << 16);
    if (fd >= 0)
        close(fd);
    if (rng_state == 0)
        rng_state = 1;
}

static unsigned hold_ticks(void)
{
    return 200 / TICK_MS + rng(1000 / TICK_MS + 1);
}

static void twinkle_start(kem_led_colour colour[], unsigned left[])
{
    int i;

    for (i = 0; i < KEM_LED_COUNT; i++) {
        colour[i] = (kem_led_colour)(KEM_LED_RED + rng(3));
        left[i] = hold_ticks();
    }
}

static void twinkle_tick(kem_led_colour colour[], unsigned left[])
{
    int i;

    for (i = 0; i < KEM_LED_COUNT; i++) {
        if (--left[i] > 0)
            continue;
        /* colours are 1..3; step by 1 or 2 so it always changes */
        colour[i] = (kem_led_colour)((colour[i] - 1 + 1 + rng(2)) % 3 + 1);
        left[i] = hold_ticks();
    }
}

static int twinkle(void)
{
    kem_led_colour colour[KEM_LED_COUNT];
    unsigned left[KEM_LED_COUNT];
    int rc = 0;

    rng_seed();
    twinkle_start(colour, left);
    while (!stop && (rc = kem_led_set_many(colour)) == 0) {
        usleep(TICK_MS * 1000);
        twinkle_tick(colour, left);
    }
    if (kem_led_set_all(KEM_LED_OFF) != 0)
        rc = -1;
    return rc;
}

/* Game lights. The patched game writes one byte to stdout per mispress: the lane
 * number, 0..13. Every LED strobes, so the lane itself isn't used. */
#define STROBE_MS 250
#define STROBE_STEP_MS 50                /* red, off, red, off, red */

static long now_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static kem_led_colour strobe_colour(long elapsed)
{
    if (elapsed >= STROBE_MS)
        return KEM_LED_GREEN;
    return (elapsed / STROBE_STEP_MS) % 2 ? KEM_LED_OFF : KEM_LED_RED;
}

/* Runs until the game closes its end of the pipe. LED errors don't stop it: if
 * it quit early, the game would be killed by SIGPIPE on the next mispress. */
static int swarm(void)
{
    int strobing = 0, rc = 0, i;
    long start = 0;

    while (!stop) {
        struct pollfd p = { STDIN_FILENO, POLLIN, 0 };
        long elapsed = now_ms() - start;
        int wait = -1, n;

        if (elapsed >= STROBE_MS)
            strobing = 0;
        if (kem_led_set_all(strobing ? strobe_colour(elapsed) : KEM_LED_GREEN) != 0)
            rc = -1;
        if (strobing)
            wait = STROBE_STEP_MS - (int)(elapsed % STROBE_STEP_MS);

        n = poll(&p, 1, wait);
        if (n < 0 && errno != EINTR)
            return -1;
        if (n > 0) {
            unsigned char lanes[64];
            ssize_t got = read(STDIN_FILENO, lanes, sizeof lanes);

            if (got <= 0)
                break;
            for (i = 0; i < got; i++) {
                if (lanes[i] < 14) {
                    strobing = 1;
                    start = now_ms();
                }
            }
        }
    }
    if (kem_led_set_all(KEM_LED_OFF) != 0)
        rc = -1;
    return rc;
}

int main(int argc, char **argv)
{
    kem_led_colour want[KEM_LED_COUNT] = { KEM_LED_OFF };
    int i, rc, do_walk = argc == 2 && strcmp(argv[1], "walk") == 0;
    int do_twinkle = argc == 2 && strcmp(argv[1], "twinkle") == 0;
    int do_swarm = (argc == 2 || argc == 3) && strcmp(argv[1], "swarm") == 0;

    if (!do_walk && !do_twinkle && !do_swarm && !(argc == 2 && strcmp(argv[1], "off") == 0)) {
        if (argc < 3 || argc % 2 == 0)
            goto usage;
        for (i = 1; i < argc; i += 2) {
            int b = parse_button(argv[i]), c = parse_colour(argv[i + 1]);
            if (b < 0 || c < 0)
                goto usage;
            want[b - 1] = (kem_led_colour)c;
        }
    }

    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);

    if (kem_led_init() != 0) {
        perror("kem_led_init");
        if (do_swarm)
            swarm();                     /* no lights, but keep the game alive */
        return 1;
    }
    rc = do_walk ? walk() : do_twinkle ? twinkle() :
         do_swarm ? swarm() : kem_led_set_many(want);
    if (rc != 0)
        perror("setting LEDs");
    kem_led_close();
    return rc != 0;

usage:
    fprintf(stderr, "usage: ledctl <1-14|page1|page2> <off|red|green|amber> ...\n"
                    "       ledctl off | walk | twinkle | swarm\n");
    return 2;
}
