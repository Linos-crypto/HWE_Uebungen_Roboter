#ifndef F_CPU
#define F_CPU 1000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <stdbool.h>
#include <stdint.h>
#include <util/atomic.h>
#include <util/delay.h>
#include <util/twi.h>

#define OLED_ADRESSE 0x3C
#define I2C_HZ 25000UL
#define TASTER_MASK (_BV(PC0) | _BV(PC1) | _BV(PC2))
#define LED_MASK _BV(PB0)
#define ENTPRELLZEIT_MS 25u

static volatile uint16_t millisekunden;
static volatile uint16_t led_rest_ms;

ISR(TIMER1_COMPA_vect)
{
    ++millisekunden;
    if (led_rest_ms && --led_rest_ms == 0) {
        PORTB &= ~LED_MASK;
    }
}

static uint16_t zeit_ms(void)
{
    uint16_t zeit;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        zeit = millisekunden;
    }
    return zeit;
}

static void led_impuls(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        PORTB |= LED_MASK;
        led_rest_ms = 1000;
    }
}

static bool twi_warte(uint8_t status)
{
    // Bei einer Busstoerung bleibt die Tasterabfrage erreichbar.
    for (uint16_t limit = 4000; limit; --limit) {
        if (TWCR & _BV(TWINT)) {
            return TW_STATUS == status;
        }
    }
    return false;
}

static bool twi_byte(uint8_t wert, uint8_t status)
{
    TWDR = wert;
    TWCR = _BV(TWINT) | _BV(TWEN);
    return twi_warte(status);
}

static bool oled_start(uint8_t kontrollbyte)
{
    TWCR = _BV(TWINT) | _BV(TWSTA) | _BV(TWEN);
    return twi_warte(TW_START)
        && twi_byte(OLED_ADRESSE << 1, TW_MT_SLA_ACK)
        && twi_byte(kontrollbyte, TW_MT_DATA_ACK);
}

static void twi_stop(void)
{
    TWCR = _BV(TWINT) | _BV(TWEN) | _BV(TWSTO);
    for (uint16_t limit = 4000; limit && (TWCR & _BV(TWSTO)); --limit) {
    }
    if (TWCR & _BV(TWSTO)) {
        TWCR = 0;
        TWCR = _BV(TWEN);
    }
}

static bool oled_befehle(const uint8_t *werte, uint8_t anzahl)
{
    bool ok = oled_start(0x00);
    for (uint8_t i = 0; ok && i < anzahl; ++i) {
        ok = twi_byte(werte[i], TW_MT_DATA_ACK);
    }
    twi_stop();
    return ok;
}

// 5 Spalten pro Buchstabe, je ein Bit pro Pixel.
static const uint8_t schrift[26][5] PROGMEM = {
    {126, 17, 17, 17, 126}, // A
    {127, 73, 73, 73, 54}, // B
    {62, 65, 65, 65, 34}, // C
    {127, 65, 65, 34, 28}, // D
    {127, 73, 73, 73, 65}, // E
    {127, 9, 9, 9, 1}, // F
    {62, 65, 73, 73, 122}, // G
    {127, 8, 8, 8, 127}, // H
    {0, 65, 127, 65, 0}, // I
    {32, 64, 65, 63, 1}, // J
    {127, 8, 20, 34, 65}, // K
    {127, 64, 64, 64, 64}, // L
    {127, 2, 12, 2, 127}, // M
    {127, 4, 8, 16, 127}, // N
    {62, 65, 65, 65, 62}, // O
    {127, 9, 9, 9, 6}, // P
    {62, 65, 81, 33, 94}, // Q
    {127, 9, 25, 41, 70}, // R
    {70, 73, 73, 73, 49}, // S
    {1, 1, 127, 1, 1}, // T
    {63, 64, 64, 64, 63}, // U
    {31, 32, 64, 32, 31}, // V
    {63, 64, 56, 64, 63}, // W
    {99, 20, 8, 20, 99}, // X
    {3, 4, 120, 4, 3}, // Y
    {97, 81, 73, 69, 67}, // Z
};

static void oled_zeile(uint8_t seite, const char *text, uint8_t breite)
{
    const uint8_t cursor[] = { (uint8_t)(0xB0 | seite), 0x00, 0x10 };
    if (!oled_befehle(cursor, sizeof cursor)) {
        return;
    }

    bool ok = oled_start(0x40);
    for (uint8_t x = 0; ok && x < breite; ) {
        char zeichen = *text;
        if (zeichen != '\0') {
            ++text;
        }
        for (uint8_t spalte = 0; ok && spalte < 6 && x < breite; ++spalte, ++x) {
            uint8_t pixel = 0;
            if (zeichen >= 'A' && zeichen <= 'Z' && spalte < 5) {
                pixel = pgm_read_byte(&schrift[zeichen - 'A'][spalte]);
            }
            ok = twi_byte(pixel, TW_MT_DATA_ACK);
        }
    }
    twi_stop();
}

static void oled_init(void)
{
    const uint8_t config[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x12,
        0x81, 0x7F, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0x2E
    };
    const uint8_t display_an[] = { 0xAF };

    TWSR = 0;
    TWBR = (F_CPU / I2C_HZ - 16UL) / 2UL;
    TWCR = _BV(TWEN);
    _delay_ms(100);
    if (!oled_befehle(config, sizeof config)) {
        return;
    }

    for (uint8_t seite = 0; seite < 8; ++seite) {
        oled_zeile(seite, "", 128);
    }
    oled_zeile(1, "ROBOTER TEST", 84);
    oled_zeile(3, "BEREIT", 84);
    oled_befehle(display_an, sizeof display_an);
}

typedef struct {
    uint8_t maske;
    const char *meldung;
    bool roh_gedrueckt;
    bool stabil_gedrueckt;
    uint16_t geaendert_ms;
} Taster;

int main(void)
{
    Taster taster[] = {
        { _BV(PC0), "TASTER LINKS",  false, false, 0 },
        { _BV(PC1), "TASTER MITTE",  false, false, 0 },
        { _BV(PC2), "TASTER RECHTS", false, false, 0 }
    };
    bool erste_meldung = true;

    // Motortreiber erhalten an beiden Richtungseingaengen LOW.
    PORTB &= ~(_BV(PB0) | _BV(PB1) | _BV(PB2));
    DDRB |= _BV(PB0) | _BV(PB1) | _BV(PB2);
    PORTD &= ~(_BV(PD5) | _BV(PD6));
    DDRD |= _BV(PD5) | _BV(PD6);

    // Taster gegen GND und interne Pull-ups fuer Taster und I2C.
    DDRC &= ~(TASTER_MASK | _BV(PC4) | _BV(PC5));
    PORTC |= TASTER_MASK | _BV(PC4) | _BV(PC5);

    TCCR1A = 0;
    OCR1A = F_CPU / 8UL / 1000UL - 1UL;
    TIFR1 = _BV(OCF1A);
    TIMSK1 = _BV(OCIE1A);
    TCCR1B = _BV(WGM12) | _BV(CS11);
    sei();

    oled_init();

    for (;;) {
        uint16_t jetzt = zeit_ms();
        uint8_t pins = PINC;
        const char *meldung = 0;

        for (uint8_t i = 0; i < sizeof taster / sizeof taster[0]; ++i) {
            Taster *t = &taster[i];
            bool gedrueckt = (pins & t->maske) == 0;
            if (gedrueckt != t->roh_gedrueckt) {
                t->roh_gedrueckt = gedrueckt;
                t->geaendert_ms = jetzt;
            }
            if (gedrueckt != t->stabil_gedrueckt &&
                (uint16_t)(jetzt - t->geaendert_ms) >= ENTPRELLZEIT_MS) {
                t->stabil_gedrueckt = gedrueckt;
                if (gedrueckt) {
                    meldung = t->meldung;
                }
            }
        }

        if (meldung) {
            led_impuls();
            oled_zeile(3, meldung, 84);
            if (erste_meldung) {
                oled_zeile(5, "GEDRUECKT", 60);
                erste_meldung = false;
            }
        }
    }
}
