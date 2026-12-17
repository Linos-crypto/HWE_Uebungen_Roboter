
/*
 * HWE-Roboter - Motor-Test
 * ATmega328P / 2x TB67H450AFNG
 *
 * Linker Motor:  IN1 PB2 (OC1B), IN2 PB1 (OC1A)
 * Rechter Motor: IN1 PD6 (OC0A), IN2 PD5 (OC0B)
 * Mittlerer Taster: PC1 (active low), Debug-LED: PB0
 *
 * Mittleren Taster druecken und loslassen: Test starten.
 * Waerend des Tests erneut druecken: sofortiger Abbruch.
 * Erst mit angehobenen Raedern und strombegrenzter Versorgung testen!
 */

#ifndef F_CPU
#define F_CPU 1000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

#define LED PB0
#define BUTTON PC1

/* Gleiche PWM-Frequenz fuer beide Timer: ca. 3,9 kHz. */
#if F_CPU == 1000000UL
#define TIMER0_CLOCK (1 << CS00)
#define TIMER1_CLOCK (1 << CS10)
#elif F_CPU == 8000000UL
#define TIMER0_CLOCK (1 << CS01)
#define TIMER1_CLOCK (1 << CS11)
#else
#error "F_CPU auf 1000000UL oder 8000000UL einstellen"
#endif

#define LEFT_MASK   ((1 << PB1) | (1 << PB2))
#define RIGHT_MASK  ((1 << PD5) | (1 << PD6))
#define COM1_MASK   ((1 << COM1A1) | (1 << COM1A0) | \
                     (1 << COM1B1) | (1 << COM1B0))
#define COM0_MASK   ((1 << COM0A1) | (1 << COM0A0) | \
                     (1 << COM0B1) | (1 << COM0B0))

static void stop_all(void)
{
    /* PWM von allen vier Ausgaengen trennen. */
    TCCR1A &= ~COM1_MASK;
    TCCR0A &= ~COM0_MASK;

    /* IN1 = IN2 = LOW: Motor im Freilauf / Standby. */
    PORTB &= ~LEFT_MASK;
    PORTD &= ~RIGHT_MASK;
}

static void motor_init(void)
{
    /* Zuerst Ausgangslatches LOW setzen, dann Ausgaenge freigeben. */
    PORTB &= ~LEFT_MASK;
    PORTD &= ~RIGHT_MASK;
    DDRB |= LEFT_MASK;
    DDRD |= RIGHT_MASK;

    /* Timer 1: Fast PWM, 8 Bit (Mode 5), TOP = 255. */
    TCCR1A = (1 << WGM10);
    TCCR1B = (1 << WGM12);
    TCNT1 = 0;
    OCR1A = 0;
    OCR1B = 0;
    TCCR1B |= TIMER1_CLOCK;

    /* Timer 0: Fast PWM, 8 Bit (Mode 3), TOP = 255. */
    TCCR0A = (1 << WGM00) | (1 << WGM01);
    TCCR0B = 0;
    TCNT0 = 0;
    OCR0A = 0;
    OCR0B = 0;
    TCCR0B |= TIMER0_CLOCK;

    stop_all();
}

/* Geschwindigkeit: -100 bis +100 Prozent.
 * Positiv = IN1 PWM, IN2 LOW.
 * Negativ = IN1 LOW, IN2 PWM.
 * 0 = Freilauf. Drehrichtung haengt von Motorpolung ab.
 */
static uint8_t duty_from_speed(int8_t speed)
{
    int16_t magnitude = speed;
    if (magnitude < 0) magnitude = -magnitude;
    if (magnitude > 100) magnitude = 100;
    return (uint8_t)((magnitude * 255U + 50U) / 100U);
}

static void motor_left(int8_t speed)
{
    /* Timer 1: IN1 = OC1B (PB2), IN2 = OC1A (PB1). */
    TCCR1A &= ~COM1_MASK;
    PORTB &= ~LEFT_MASK;

    if (speed > 0) {
        OCR1B = duty_from_speed(speed);
        TCCR1A |= (1 << COM1B1);
    } else if (speed < 0) {
        OCR1A = duty_from_speed(speed);
        TCCR1A |= (1 << COM1A1);
    }
}

static void motor_right(int8_t speed)
{
    /* Timer 0: IN1 = OC0A (PD6), IN2 = OC0B (PD5). */
    TCCR0A &= ~COM0_MASK;
    PORTD &= ~RIGHT_MASK;

    if (speed > 0) {
        OCR0A = duty_from_speed(speed);
        TCCR0A |= (1 << COM0A1);
    } else if (speed < 0) {
        OCR0B = duty_from_speed(speed);
        TCCR0A |= (1 << COM0B1);
    }
}

static uint8_t button_pressed(void)
{
    /* Der Taster schaltet PC1 gegen GND (active low). */
    return (PINC & (1 << BUTTON)) == 0;
}

static uint8_t wait_or_abort(uint16_t milliseconds)
{
    while (milliseconds >= 10) {
        if (button_pressed()) {
            stop_all();
            PORTB &= ~(1 << LED);
            return 0;
        }
        _delay_ms(10);
        milliseconds -= 10;
    }
    return 1;
}

/* Beim Start erst auf Loslassen des Tasters warten. */
static void wait_for_start(void)
{
    uint8_t ticks = 0;

    while (button_pressed()) {
        _delay_ms(10);
    }

    while (1) {
        if (button_pressed()) {
            _delay_ms(30);             /* Entprellen */
            if (button_pressed()) {
                while (button_pressed()) {
                    _delay_ms(10);
                }
                _delay_ms(30);
                if (!button_pressed()) break;
            }
        }
        _delay_ms(10);
        if (++ticks >= 25) {
            PORTB ^= (1 << LED);
            ticks = 0;
        }
    }
    PORTB &= ~(1 << LED);
}

typedef void (*MotorFunction)(int8_t);

/* Eine Drehrichtung mit drei PWM-Stufen testen. */
static uint8_t test_direction(MotorFunction motor, int8_t direction)
{
    static const int8_t speeds[] = {60, 80, 100};

    PORTB |= (1 << LED);
    for (uint8_t i = 0; i < sizeof(speeds) / sizeof(speeds[0]); i++) {
        if (button_pressed()) {
            stop_all();
            PORTB &= ~(1 << LED);
            return 0;
        }
        motor((int8_t)(speeds[i] * direction));

        if (!wait_or_abort(500)) return 0;
    }

    motor(0);
    PORTB &= ~(1 << LED);

    /* Vor Richtungswechsel abwarten, bis das Rad ausläuft. */
    return wait_or_abort(2000);
}

static uint8_t test_motors(void)
{
    return test_direction(motor_left,   1)
        && test_direction(motor_left,  -1)
        && test_direction(motor_right,  1)
        && test_direction(motor_right, -1);
}

int main(void)
{
    /* Definierter Stillstand vor Beginn. */
    motor_init();

    DDRB |= (1 << LED);
    PORTB &= ~(1 << LED);

    /* Mittlerer Taster PC1 als Eingang mit internem Pull-up. */
    DDRC &= ~(1 << BUTTON);
    PORTC |= (1 << BUTTON);

    while (1) {
        wait_for_start();

        uint8_t success = test_motors();
        stop_all();

        /* Drei langsame Blinkimpulse = fertig,
         * drei schnelle Blinkimpulse = abgebrochen.
         */
        for (uint8_t i = 0; i < 3; i++) {
            PORTB |= (1 << LED);
            if (success) _delay_ms(300);
            else         _delay_ms(100);
            PORTB &= ~(1 << LED);
            if (success) _delay_ms(300);
            else         _delay_ms(100);
        }

        /* Kein automatischer Neustart: neuer Tastendruck erforderlich. */
    }
}



