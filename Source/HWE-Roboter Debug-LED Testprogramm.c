/*
 * HWE-Roboter – Testprogramm Debug-LED
 *
 * Hardware (laut KiCad-Platine):
 *   D1 (Debug-LED) -- R6 82 Ohm -- PB0 (Pin 12, ATmega328P TQFP-32)
 *   Kathode von D1 an GND  ->  PB0 = HIGH  =>  LED an
 *
 * Takt: Kein Quarz bestueckt (XTAL1/XTAL2 frei).
 *   Werkseinstellung: interner RC-Oszillator 8 MHz mit CKDIV8 -> 1 MHz.
 *   Falls CKDIV8 deaktiviert wurde, F_CPU auf 8000000UL aendern.
 */

#ifndef F_CPU
#define F_CPU 1000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>

#define LED_DDR   DDRB
#define LED_PORT  PORTB
#define LED_PIN   PB0

int main(void)
{
    LED_DDR |= (1 << LED_PIN);          /* PB0 als Ausgang */

    while (1)
    {
        LED_PORT ^= (1 << LED_PIN);     /* LED umschalten */
        _delay_ms(500);                 /* 0,5 s an, 0,5 s aus -> 1 Hz */
    }
}
