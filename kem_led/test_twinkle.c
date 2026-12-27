/* Host test for the twinkle pattern: 10 simulated minutes, several seeds. */
#define main ledctl_main
#include "ledctl.c"
#undef main

#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

int main(void)
{
    kem_led_colour c[KEM_LED_COUNT], old[KEM_LED_COUNT];
    unsigned left[KEM_LED_COUNT], seed;
    int i, t;

    for (seed = 1; seed <= 20; seed++) {
        int count[KEM_LED_COUNT][4] = {{0}}, age[KEM_LED_COUNT] = {0}, together = 0;
        rng_state = seed * 2654435761u;
        twinkle_start(c, left);
        for (t = 0; t < 12000; t++) {
            int changed = 0;
            memcpy(old, c, sizeof c);
            twinkle_tick(c, left);
            for (i = 0; i < KEM_LED_COUNT; i++) {
                CHECK(c[i] >= KEM_LED_RED && c[i] <= KEM_LED_AMBER);   /* always lit */
                count[i][c[i]]++;
                age[i]++;
                if (c[i] != old[i]) {
                    if (t > 24) CHECK(age[i] >= 4 && age[i] <= 24);    /* 200-1200 ms */
                    age[i] = 0;
                    changed++;
                } else
                    CHECK(age[i] <= 24);
            }
            together += changed == KEM_LED_COUNT;
        }
        CHECK(together == 0);                                          /* not in lockstep */
        for (i = 0; i < KEM_LED_COUNT; i++)
            for (t = 1; t <= 3; t++)
                CHECK(count[i][t] > 3000 && count[i][t] < 5000);       /* about a third each */
    }
    puts("twinkle tests passed");
    return 0;
}
