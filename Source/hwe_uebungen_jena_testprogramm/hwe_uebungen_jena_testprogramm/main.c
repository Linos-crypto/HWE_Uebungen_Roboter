/*
 * hwe_uebungen_jena_testprogramm.c
 *
 * Created: 19.11.2026 11:36:55
 * Author : BaMiLiNoVi
 */ 

#define F_CPU 1000000UL  // CPU-Takt: 1 MHz

#include <avr/io.h>
#include <util/delay.h>

int main(void)
{
	DDRB |= (1 << PB0);  // LED-Pin als Ausgang

	while (1)
	{
		PORTB |= (1 << PB0);   // LED einschalten
		_delay_ms(500);

		PORTB &= ~(1 << PB0);  // LED ausschalten
		_delay_ms(500);
	}
}

