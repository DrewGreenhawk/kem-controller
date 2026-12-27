/* kem_led.h - button LEDs on the KEM (dvf9918, shift-register board version).
 *
 *     kem_led_init();                          // turns every LED off
 *     kem_led_set(4, KEM_LED_AMBER);
 *     kem_led_set(KEM_LED_PAGE1, KEM_LED_RED);
 *     kem_led_close();                         // LEDs keep their last colour
 *
 * Functions return 0 on success, or -1 with errno set.
 * Not thread-safe, and only one process should drive the LEDs at a time.
 */
#ifndef KEM_LED_H
#define KEM_LED_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    KEM_LED_OFF   = 0,
    KEM_LED_RED   = 1,
    KEM_LED_GREEN = 2,
    KEM_LED_AMBER = 3            /* red + green */
} kem_led_colour;

/* Side buttons are 1..14. The two page buttons at the bottom follow. */
#define KEM_LED_PAGE1 15
#define KEM_LED_PAGE2 16
#define KEM_LED_COUNT 16

int  kem_led_init(void);
int  kem_led_set(int button, kem_led_colour colour);
int  kem_led_set_all(kem_led_colour colour);

/* Set all LEDs with one shift-register update; best for animation.
 * colours[0] is button 1, colours[14] is page 1, colours[15] is page 2. */
int  kem_led_set_many(const kem_led_colour colours[KEM_LED_COUNT]);

/* Releases the files. Call kem_led_set_all(KEM_LED_OFF) first to go dark. */
void kem_led_close(void);

#ifdef __cplusplus
}
#endif
#endif
