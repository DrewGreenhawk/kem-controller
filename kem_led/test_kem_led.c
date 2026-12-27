/* Host test: runs the driver against a simulated KEM. No hardware needed. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static struct { int exported, out, value; } pins[160];
static unsigned shift_reg, latched;
static int open_files, shift_clocks, fail_pin = -1;
static int bad_pin;       /* a pin outside the LED set was touched */
static int inverted_flash;

static int allowed(int p)
{
    static const int ok[] = { 2, 112,120,111,121,4,5,113,33,6,35,46,63,108,109,72,137, 129,130,133,139 };
    size_t i;
    for (i = 0; i < sizeof ok / sizeof *ok; i++) if (ok[i] == p) return 1;
    return 0;
}

static void drive(int p, int v)
{
    int rising = v && !pins[p].value;
    pins[p].value = v;
    if (p == 130 && !v) shift_reg = latched = 0;
    if (p == 129 && rising) { shift_reg = ((shift_reg << 1) | (unsigned)pins[133].value) & 0xffff; shift_clocks++; }
    if (p == 139 && rising) latched = shift_reg;
    if ((p == 33 || p == 6 || p == 35) && !v && pins[p].out) inverted_flash = 1;
}

/* fd = 1000 + pin*4 + kind; kind 0 value, 1 direction. 999 is export. */
static int sim_path(const char *path, int *kind)
{
    int p; char leaf[32];
    if (strcmp(path, "/sys/class/gpio/export") == 0) return -2;
    CHECK(sscanf(path, "/sys/class/gpio/gpio%d/%31s", &p, leaf) == 2);
    *kind = strcmp(leaf, "direction") == 0;
    CHECK(*kind || strcmp(leaf, "value") == 0);
    if (!allowed(p)) bad_pin = 1;
    return p;
}
static int sim_access(const char *path, int mode)
{
    int k, p = sim_path(path, &k); (void)mode;
    if (pins[p].exported) return 0;
    errno = ENOENT; return -1;
}
static int sim_open(const char *path, int flags)
{
    int k = 0, p = sim_path(path, &k); (void)flags;
    if (p == -2) { open_files++; return 999; }
    if (!pins[p].exported) { errno = ENOENT; return -1; }
    if (p == fail_pin && !k) { errno = EACCES; return -1; }
    open_files++;
    return 1000 + p * 4 + k;
}
static int sim_close(int fd) { CHECK(fd >= 999); open_files--; return 0; }
static ssize_t sim_read(int fd, void *buf, size_t n)
{
    const char *s = pins[(fd - 1000) / 4].out ? "out\n" : "in\n";
    CHECK((fd - 1000) % 4 == 1 && n >= 4);
    memcpy(buf, s, strlen(s)); return (ssize_t)strlen(s);
}
static ssize_t sim_pwrite(int fd, const void *buf, size_t n, off_t off)
{
    char t[16] = ""; int p;
    CHECK(off == 0 && n < sizeof t); memcpy(t, buf, n);
    if (fd == 999) {
        p = atoi(t); if (!allowed(p)) bad_pin = 1;
        if (pins[p].exported) { errno = EBUSY; return -1; }
        pins[p].exported = 1; return (ssize_t)n;
    }
    p = (fd - 1000) / 4;
    if ((fd - 1000) % 4) {
        CHECK(!strcmp(t, "high") || !strcmp(t, "low"));
        drive(p, t[0] == 'h'); pins[p].out = 1;
    } else {
        CHECK(!strcmp(t, "0") || !strcmp(t, "1"));
        if (!pins[p].out) { errno = EPERM; return -1; }
        drive(p, t[0] == '1');
    }
    return (ssize_t)n;
}

#define access sim_access
#define open sim_open
#define close sim_close
#define read sim_read
#define pwrite sim_pwrite
#include "kem_led.c"

/* What a person would see, written out from the hardware test results. */
static int seen(int button)
{
#define HI(p) (pins[p].value)
#define LO(p) (!pins[p].value)
#define SR(b) ((int)(latched >> (b)) & 1)
    switch (button) {
    case 1:  return HI(112) | HI(120) << 1;
    case 2:  return HI(111) | HI(121) << 1;
    case 3:  return HI(4)   | HI(5)   << 1;
    case 4:  return HI(113) | LO(33)  << 1;
    case 5:  return LO(6)   | LO(35)  << 1;
    case 6:  return HI(46)  | HI(63)  << 1;
    case 7:  return HI(108) | HI(109) << 1;
    case 8:  return HI(72)  | HI(137) << 1;
    case 9:  return SR(0)  | SR(1)  << 1;
    case 10: return SR(2)  | SR(3)  << 1;
    case 11: return SR(4)  | SR(5)  << 1;
    case 12: return SR(6)  | SR(7)  << 1;
    case 13: return SR(8)  | SR(9)  << 1;
    case 14: return SR(10) | SR(11) << 1;
    case KEM_LED_PAGE1: return SR(14) | SR(15) << 1;
    case KEM_LED_PAGE2: return SR(12) | SR(13) << 1;
    }
    return -1;
}
static void check_only(int button, int colour)
{
    int b;
    for (b = 1; b <= 16; b++) CHECK(seen(b) == (b == button ? colour : 0));
}

int main(void)
{
    kem_led_colour many[16];
    int b, c, n, round;

    CHECK(kem_led_set(1, KEM_LED_RED) == -1 && errno == ENODEV);

    /* Round 0: nothing exported. Round 1: as the stock app leaves it, with junk lit. */
    for (round = 0; round < 2; round++) {
        memset(pins, 0, sizeof pins); inverted_flash = 0;
        if (round) {
            for (b = 0; b < 160; b++) if (allowed(b)) pins[b].exported = pins[b].out = pins[b].value = 1;
            latched = shift_reg = 0x1234;
        }
        CHECK(kem_led_init() == 0);
        check_only(0, 0);
        CHECK(!inverted_flash && pins[2].value == 1 && pins[130].value == 1);
        for (b = 1; b <= 16; b++) {
            for (c = 1; c <= 3; c++) { CHECK(kem_led_set(b, (kem_led_colour)c) == 0); check_only(b, c); }
            CHECK(kem_led_set(b, KEM_LED_OFF) == 0); check_only(0, 0);
        }
        kem_led_close();
        CHECK(open_files == 0);
    }

    CHECK(kem_led_init() == 0);
    for (b = 0; b < 16; b++) many[b] = (kem_led_colour)((b + 1) % 4);
    n = shift_clocks;
    CHECK(kem_led_set_many(many) == 0);
    for (b = 0; b < 16; b++) CHECK(seen(b + 1) == (b + 1) % 4);
    CHECK(shift_clocks == n + 16);                        /* one update, not eight */
    CHECK(kem_led_set(1, KEM_LED_AMBER) == 0 && shift_clocks == n + 16);
    CHECK(seen(1) == 3 && seen(2) == 2 && seen(9) == 1);  /* others unchanged */

    CHECK(kem_led_set(0, KEM_LED_RED) == -1 && errno == EINVAL);
    CHECK(kem_led_set(17, KEM_LED_RED) == -1 && errno == EINVAL);
    CHECK(kem_led_set(1, (kem_led_colour)4) == -1 && errno == EINVAL);
    CHECK(seen(1) == 3);
    kem_led_close();
    CHECK(seen(1) == 3 && open_files == 0);               /* close leaves LEDs lit */

    fail_pin = 139;
    CHECK(kem_led_init() == -1 && errno == EACCES && open_files == 0);
    fail_pin = -1;
    CHECK(kem_led_init() == 0);
    kem_led_close();

    CHECK(!bad_pin && open_files == 0);
    puts("all tests passed");
    return 0;
}
