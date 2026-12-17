#ifndef F_CPU
#define F_CPU 1000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <stdbool.h>
#include <stdint.h>

#include <util/delay.h>
#include <util/twi.h>

#define OLED_ADRESSE 0x3C
#define I2C_HZ 25000UL
#define TASTER_MASK (_BV(PC0) | _BV(PC1) | _BV(PC2))
#define LED_MASK _BV(PB0)
#define LINKS_MASK (_BV(PB1) | _BV(PB2))
#define RECHTS_MASK (_BV(PD5) | _BV(PD6))
#define ENTPRELLZEIT_MS 20u
#define RICHTUNGS_PAUSE_MS 150u

// Auf 1 setzen, wenn der jeweilige Motor andersherum angeschlossen ist.
#define LINKS_INVERTIERT 0
#define RECHTS_INVERTIERT 0

enum {
    MOTOR_LINKS_AN = 1u << 0,
    MOTOR_RECHTS_AN = 1u << 1,
    RICHTUNG_RUECKWAERTS = 1u << 2,
    RICHTUNGSWECHSEL = 1u << 3
};

static volatile uint8_t anzeige_status;

static void motoren_setzen(bool links, bool rechts, bool rueckwaerts)
{
    uint8_t portb = PORTB & ~(LINKS_MASK | LED_MASK);
    uint8_t portd = PORTD & ~RECHTS_MASK;

    if (links) {
        portb |= (rueckwaerts ^ LINKS_INVERTIERT) ? _BV(PB2) : _BV(PB1);
    }
    if (rechts) {
        portd |= (rueckwaerts ^ RECHTS_INVERTIERT) ? _BV(PD6) : _BV(PD5);
    }
    if (links || rechts) {
        portb |= LED_MASK;
    }
    PORTB = portb;
    PORTD = portd;
}

static bool motortaster(uint8_t gedrueckt, uint8_t maske, uint8_t *dauer)
{
    // Beim Loslassen sofort abschalten. Einschalten erst nach Entprellung.
    if (!(gedrueckt & maske)) {
        *dauer = 0;
    } else if (*dauer < ENTPRELLZEIT_MS) {
        ++*dauer;
    }
    return *dauer == ENTPRELLZEIT_MS;
}

// Abfrage und Motorsteuerung laufen auch waehrend eines OLED-Transfers weiter.
ISR(TIMER1_COMPA_vect)
{
    static uint8_t links_ms;
    static uint8_t rechts_ms;
    static uint8_t mitte_ms;
    static bool mitte_stabil;
    static bool rueckwaerts;
    static uint8_t pause_ms;

    uint8_t gedrueckt = (uint8_t)~PINC & TASTER_MASK;
    bool links = motortaster(gedrueckt, _BV(PC0), &links_ms);
    bool rechts = motortaster(gedrueckt, _BV(PC2), &rechts_ms);
    bool mitte = (gedrueckt & _BV(PC1)) != 0;

    if (pause_ms) {
        --pause_ms;
    }
    if (mitte == mitte_stabil) {
        mitte_ms = 0;
    } else if (++mitte_ms >= ENTPRELLZEIT_MS) {
        mitte_stabil = mitte;
        mitte_ms = 0;
        if (mitte_stabil) {
            rueckwaerts = !rueckwaerts;
            pause_ms = RICHTUNGS_PAUSE_MS;
        }
    }

    links = links && pause_ms == 0;
    rechts = rechts && pause_ms == 0;
    motoren_setzen(links, rechts, rueckwaerts);
    anzeige_status = (links ? MOTOR_LINKS_AN : 0)
                   | (rechts ? MOTOR_RECHTS_AN : 0)
                   | (rueckwaerts ? RICHTUNG_RUECKWAERTS : 0)
                   | (pause_ms ? RICHTUNGSWECHSEL : 0);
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
    oled_zeile(1, "MOTORTEST", 84);

    oled_befehle(display_an, sizeof display_an);
}

static const char *motor_meldung(uint8_t status)
{
    switch (status & (MOTOR_LINKS_AN | MOTOR_RECHTS_AN | RICHTUNGSWECHSEL)) {
    case MOTOR_LINKS_AN:
        return "MOTOR LINKS AN";
    case MOTOR_RECHTS_AN:
        return "MOTOR RECHTS AN";
    case MOTOR_LINKS_AN | MOTOR_RECHTS_AN:
        return "BEIDE MOTOREN AN";
    case RICHTUNGSWECHSEL:
        return "RICHTUNGSWECHSEL";
    default:
        return "MOTOREN AUS";
    }
}

int main(void)
{
    // LOW an beiden Eingaengen bedeutet STOP am TB67H450AFNG.
    PORTB &= ~(LED_MASK | LINKS_MASK);
    PORTD &= ~RECHTS_MASK;
    DDRB |= LED_MASK | LINKS_MASK;
    DDRD |= RECHTS_MASK;

    // Die Taster schalten gegen GND.
    DDRC &= ~(TASTER_MASK | _BV(PC4) | _BV(PC5));
    PORTC |= TASTER_MASK | _BV(PC4) | _BV(PC5);

    oled_init();

    TCCR1A = 0;
    OCR1A = F_CPU / 8UL / 1000UL - 1UL;
    TIFR1 = _BV(OCF1A);
    TIMSK1 = _BV(OCIE1A);
    TCCR1B = _BV(WGM12) | _BV(CS11);
    sei();

    uint8_t zuletzt = 0xFF;
    for (;;) {
        uint8_t status = anzeige_status;
        const uint8_t motor_status = MOTOR_LINKS_AN | MOTOR_RECHTS_AN | RICHTUNGSWECHSEL;
        if ((status ^ zuletzt) & motor_status) {
            oled_zeile(3, motor_meldung(status), 96);
        }
        // Fuer die zweite Zeile den aktuellen Zustand erneut lesen.
        uint8_t richtung = anzeige_status & RICHTUNG_RUECKWAERTS;
        if ((richtung ^ zuletzt) & RICHTUNG_RUECKWAERTS) {
            oled_zeile(5, richtung ? "RICHTUNG RUECKWAERTS" : "RICHTUNG VORWAERTS", 120);
        }
        zuletzt = (status & motor_status) | richtung;
    }
}
