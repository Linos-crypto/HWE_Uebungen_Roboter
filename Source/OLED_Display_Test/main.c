/*
 * HWE-Roboter - SSD1306 OLED-Funktionstest (128 x 64)
 * Controller: ATmega328P, interner Takt 1 MHz (ggf. F_CPU anpassen)
 * I2C: PC4 = SDA, PC5 = SCL; Pull-ups nach 3,3 V erforderlich.
 *
 * Ablauf: alle Pixel an -> Schachbrett -> OLED OK.
 * Debug-LED PB0: dauerhaft an = alle I2C-Transfers bestaetigt;
 *                blinkend = I2C-Fehler/kein Display-ACK.
 * TWI funktioniert ohne Arduino-Bibliotheken.
 */

#ifndef F_CPU
#define F_CPU 1000000UL
#endif

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <util/twi.h>
#include <util/delay.h>
#include <stdint.h>

#if F_CPU >= 8000000UL
#define SCL_FREQ 100000UL
#else
#define SCL_FREQ 25000UL
#endif
#define TWBR_VALUE ((F_CPU / SCL_FREQ - 16UL) / 2UL)

#if TWBR_VALUE < 10UL || TWBR_VALUE > 255UL
#error "F_CPU oder SCL_FREQ anpassen"
#endif

#define LED PB0
static uint8_t oled_addr = 0x3C;  /* 7-Bit-Adresse */

/* Hardware-TWI des ATmega328P */
static uint8_t twi_wait(void)
{
    uint16_t timeout = 10000;
    while (!(TWCR & (1 << TWINT))) {
        if (--timeout == 0) return 0;
        _delay_us(1);
    }
    return 1;
}

static void twi_init(void)
{
    DDRC &= ~((1 << PC4) | (1 << PC5));
    PORTC &= ~((1 << PC4) | (1 << PC5));  /* externe Pull-ups */
    TWSR = 0;                            /* Prescaler = 1 */
    TWBR = (uint8_t)TWBR_VALUE;
    TWCR = (1 << TWEN);
}

static uint8_t twi_stop(void)
{
    uint16_t timeout = 10000;
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
    while (TWCR & (1 << TWSTO)) {
        if (--timeout == 0) {
            TWCR = 0;
            TWCR = (1 << TWEN);
            return 0;
        }
        _delay_us(1);
    }
    return 1;
}

static uint8_t twi_start(uint8_t address)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    if (!twi_wait()) return 0;
    if (TW_STATUS != TW_START && TW_STATUS != TW_REP_START) return 0;

    TWDR = (uint8_t)(address << 1);       /* Write-Bit = 0 */
    TWCR = (1 << TWINT) | (1 << TWEN);
    return twi_wait() && TW_STATUS == TW_MT_SLA_ACK;
}

static uint8_t twi_write(uint8_t value)
{
    TWDR = value;
    TWCR = (1 << TWINT) | (1 << TWEN);
    return twi_wait() && TW_STATUS == TW_MT_DATA_ACK;
}

static uint8_t oled_probe(uint8_t address)
{
    uint8_t ack = twi_start(address);
    uint8_t stopped = twi_stop();
    return ack && stopped;
}

static uint8_t oled_begin(uint8_t control)
{
    if (twi_start(oled_addr) && twi_write(control)) return 1;
    twi_stop();
    return 0;
}

/* SSD1306: 0x00 = Befehle, 0x40 = Pixeldaten */
static uint8_t oled_commands(const uint8_t *data, uint8_t count)
{
    if (!oled_begin(0x00)) return 0;
    while (count--) {
        if (!twi_write(*data++)) {
            twi_stop();
            return 0;
        }
    }
    return twi_stop();
}

static uint8_t oled_command(uint8_t cmd)
{
    return oled_commands(&cmd, 1);
}

static uint8_t oled_init(void)
{
    const uint8_t init[] = {
        0xAE,             /* Display AUS */
        0xD5, 0x80,       /* Display-Takt */
        0xA8, 0x3F,       /* 64 Zeilen */
        0xD3, 0x00,       /* Display-Offset */
        0x40,             /* Startzeile 0 */
        0x8D, 0x14,       /* interne Ladungspumpe EIN */
        0x20, 0x00,       /* horizontale Adressierung */
        0xA1, 0xC8,       /* Segment-/COM-Richtung */
        0xDA, 0x12,       /* COM-Konfiguration 128 x 64 */
        0x81, 0x7F,       /* Kontrast */
        0xD9, 0xF1,       /* Precharge */
        0xDB, 0x20,       /* VCOMH: ca. 0,77 x VCC */
        0xA4, 0xA6,       /* RAM-Anzeige, normal */
        0x2E              /* Scrollen AUS */
    };
    return oled_commands(init, sizeof(init));
}

static uint8_t oled_window(uint8_t col0, uint8_t col1,
                           uint8_t page0, uint8_t page1)
{
    const uint8_t cmd[] = {0x21, col0, col1, 0x22, page0, page1};
    return oled_commands(cmd, sizeof(cmd));
}

/* Gesamtes Display loeschen oder Schachbrett ausgeben. */
static uint8_t oled_fill(uint8_t checkerboard)
{
    if (!oled_window(0, 127, 0, 7) || !oled_begin(0x40)) return 0;

    for (uint16_t i = 0; i < 1024; i++) {
        uint8_t data = checkerboard ? ((i & 1) ? 0x55 : 0xAA) : 0x00;
        if (!twi_write(data)) {
            twi_stop();
            return 0;
        }
    }
    return twi_stop();
}

/* Eigene 5x7-Zeichen fuer "OLED OK" (spaltenweise).
 * 2x vergroessert: 84 x 16 Pixel, mittig auf dem Display.
 */
static const uint8_t text_glyphs[7][5] PROGMEM = {
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* O */
    {0x7F, 0x40, 0x40, 0x40, 0x40}, /* L */
    {0x7F, 0x49, 0x49, 0x49, 0x41}, /* E */
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, /* D */
    {0x00, 0x00, 0x00, 0x00, 0x00}, /* Leerzeichen */
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* O */
    {0x7F, 0x08, 0x14, 0x22, 0x41}  /* K */
};

static uint8_t oled_text(void)
{
    if (!oled_fill(0)) return 0;
    if (!oled_window(22, 105, 3, 4) || !oled_begin(0x40)) return 0;

    for (uint8_t page = 0; page < 2; page++) {
        for (uint8_t character = 0; character < 7; character++) {
            for (uint8_t col = 0; col < 6; col++) {
                uint8_t glyph = col < 5
                    ? pgm_read_byte(&text_glyphs[character][col]) : 0;
                uint16_t scaled = 0;
                for (uint8_t bit = 0; bit < 7; bit++) {
                    if (glyph & (1 << bit)) {
                        scaled |= (uint16_t)3 << (2 * bit);
                    }
                }
                uint8_t data = (uint8_t)(scaled >> (8 * page));
                if (!twi_write(data) || !twi_write(data)) {
                    twi_stop();
                    return 0;
                }
            }
        }
    }
    return twi_stop();
}

static void error_blink(void)
{
    while (1) {
        PORTB ^= (1 << LED);
        _delay_ms(250);
    }
}

int main(void)
{
    DDRB |= (1 << LED);
    PORTB &= ~(1 << LED);

    /* Sensor-CSB im I2C-Modus high halten (neues Board). */
    PORTC |= (1 << PC3);
    DDRC |= (1 << PC3);

    /* Motor-Pins bewusst nicht als Ausgaenge konfigurieren. */
    twi_init();
    _delay_ms(100);

    /* Uebliche SSD1306-I2C-Adressen automatisch testen. */
    if (oled_probe(0x3C)) {
        oled_addr = 0x3C;
    } else if (oled_probe(0x3D)) {
        oled_addr = 0x3D;
    } else {
        error_blink();
    }

    if (!oled_init() || !oled_fill(0) || !oled_command(0xAF))
        error_blink();

    /* Test 1: alle Pixel leuchten kurz. */
    if (!oled_command(0xA5)) error_blink();
    _delay_ms(300);
    if (!oled_command(0xA4)) error_blink();
    _delay_ms(300);

    /* Test 2: abwechselnd helle und dunkle Pixel. */
    if (!oled_fill(1)) error_blink();
    _delay_ms(1500);

    /* Test 3: Text anzeigen. */
    if (!oled_text()) error_blink();
    PORTB |= (1 << LED);

    while (1) {
        /* "OLED OK" bleibt sichtbar. */
    }
}

