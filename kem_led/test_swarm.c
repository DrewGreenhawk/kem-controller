/* Host test for the game lights: real pipe and clock, recorded LED calls. */
#define main ledctl_main
#include "ledctl.c"
#undef main
#include <sys/wait.h>

#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static struct { long t; kem_led_colour c; } rec[500];
static int nrec, init_fails, went_dark;

int kem_led_init(void) { if (init_fails) { errno = EACCES; return -1; } return 0; }
void kem_led_close(void) { }
int kem_led_set(int b, kem_led_colour c) { (void)b; (void)c; return 0; }
int kem_led_set_many(const kem_led_colour c[KEM_LED_COUNT]) { (void)c; return 0; }
int kem_led_set_all(kem_led_colour c)
{
    CHECK(nrec < 500);
    went_dark = c == KEM_LED_OFF;
    rec[nrec].t = now_ms();
    rec[nrec++].c = c;
    return init_fails ? -1 : 0;
}

#define KEYS "521,113,59,182,119,523,234,514,115,158,114,513,352,139"

/* Child plays the game: waits `ms`, sends each lane, waits, closes the pipe. */
static int play(char *keymap, const char *lanes, int n, int gap_ms)
{
    char *argv[] = { "ledctl", "swarm", keymap, NULL };
    int fd[2], st, i, rc;
    pid_t pid;

    nrec = went_dark = 0;
    CHECK(pipe(fd) == 0);
    pid = fork();
    if (pid == 0) {
        close(fd[0]);
        usleep(100000);
        for (i = 0; i < n; i++) {
            if (write(fd[1], lanes + i, 1) != 1) _exit(1);
            usleep(gap_ms * 1000);
        }
        usleep(400000);
        _exit(0);
    }
    close(fd[1]);
    dup2(fd[0], 0);
    close(fd[0]);
    rc = ledctl_main(3, argv);
    CHECK(waitpid(pid, &st, 0) == pid && WIFEXITED(st) && WEXITSTATUS(st) == 0);
    return rc;
}

/* Returns ms from first red to back to green. The last call is the final "off". */
static long strobe(int *reds)
{
    long from = 0, to = 0;
    int k;

    *reds = 0;
    CHECK(rec[0].c == KEM_LED_GREEN && rec[nrec - 2].c == KEM_LED_GREEN && went_dark);
    for (k = 1; k < nrec - 1; k++) {
        CHECK(rec[k].c != KEM_LED_AMBER);
        if (rec[k].c == KEM_LED_RED && rec[k - 1].c != KEM_LED_RED) (*reds)++;
        if (rec[k].c != KEM_LED_GREEN && !from) from = rec[k].t;
        if (rec[k].c == KEM_LED_GREEN && from && !to) to = rec[k].t;
    }
    return to - from;
}

int main(void)
{
    static char keys[] = KEYS;
    char lane;
    int reds;
    long ms;

    CHECK(play(keys, "", 0, 0) == 0);                        /* clean game: solid green */
    CHECK(strobe(&reds) == 0 && reds == 0);

    for (lane = 0; lane < 14; lane += 13) {                  /* first and last lane */
        CHECK(play(keys, &lane, 1, 0) == 0);
        ms = strobe(&reds);
        printf("strobe: %ld ms, %d red flashes\n", ms, reds);
        CHECK(ms >= 245 && ms <= 290 && reds == 3);
    }

    CHECK(play(keys, "\x04\x09", 2, 125) == 0);              /* second mispress restarts it */
    ms = strobe(&reds); CHECK(ms >= 365 && ms <= 420);

    CHECK(play(keys, "\x0e\xff", 2, 10) == 0);               /* junk is ignored */
    CHECK(strobe(&reds) == 0 && reds == 0);

    init_fails = 1;                                          /* LEDs broken: game still survives */
    CHECK(play(keys, "\x01\x02\x03", 3, 20) == 1);
    puts("swarm tests passed");
    return 0;
}
