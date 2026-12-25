/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#include <avr/io.h>

#include "spi.h"

/**
 * Initialize 2 SPI ports.
 */
inline void spi_init(void) {
    // SPI1
    // Chipselect: SD, flash, TFT
    spi1_cs_none();
    DDRA |= _BV(PA5) | _BV(PA6) | _BV(PA7);

    // MOSI, SCK
    DDRB |= _BV(PB5) | _BV(PB7);
    PORTB &= ~_BV(PB7);

    // MISO
    DDRB &= ~_BV(PB6);

    SPCR = _BV(SPE) | _BV(MSTR) | _BV(SPR0);

    // SPI2
    // Chipselect: RAM
    spi2_cs_none();
    DDRB |= _BV(PB1);

    // MOSI, SCK
    DDRD |= _BV(PD3) | _BV(PD4);
    PORTD &= ~_BV(PD4);

    // MISO
    DDRD &= ~_BV(PD2);

    // Enable buffers
    DDRB |= _BV(PB4);
    PORTB &= ~_BV(PB4);
}

inline void spi1_cs_none(void) {
    PORTA |= _BV(PA5) | _BV(PA6) | _BV(PA7);
    // The SD-card and the TFT use the CPU clock / 16.
    SPCR = _BV(SPE) | _BV(MSTR) | _BV(SPR0);
#if defined(SPI2X)
    SPSR = 0;
#endif
}

inline void spi1_cs_sd(void) {
    PORTA &= ~_BV(PA5);
}

inline void spi1_cs_flash(void) {
    // The flash uses the CPU clock / 2, or / 4 on a part without SPI2X.
    SPCR = _BV(SPE) | _BV(MSTR);
#if defined(SPI2X)
    SPSR = _BV(SPI2X);
#endif
    PORTA &= ~_BV(PA6);
}

inline void spi1_cs_tft(void) {
    PORTA &= ~_BV(PA7);
}

inline uint8_t spi1_receive(void) {
    // Must be 0xFF for sd-card.
    SPDR = 0xFF;
    loop_until_bit_is_set(SPSR, SPIF);
    return SPDR;
}

inline void spi1_transmit(uint8_t byte) {
    SPDR = byte;
    loop_until_bit_is_set(SPSR, SPIF);
}

inline void spi2_cs_none() {
    PORTB |= _BV(PB1);
}

inline void spi2_cs_ram() {
    PORTB &= ~_BV(PB1);
}

/**
 * Transmits the most significant bit in MODE0 and returns the shifted byte.
 */
static inline uint8_t spi2_transmit_bit(uint8_t byte) {
    PORTD &= ~_BV(PD3);
    if (byte & 0x80) {
        PORTD |= _BV(PD3);
    }
    PORTD |= _BV(PD4);
    PORTD &= ~_BV(PD4);
    return byte << 1;
}

/**
 * Receives a bit in MODE0 and returns the byte with the bit shifted in.
 */
static inline uint8_t spi2_receive_bit(uint8_t byte) {
    byte <<= 1;
    PORTD |= _BV(PD4);
    if (PIND & _BV(PD2)) {
        byte |= 1;
    }
    PORTD &= ~_BV(PD4);
    return byte;
}

// The bits are unrolled because a loop counter costs more than the transfer.
__attribute__((optimize("O2"))) void spi2_transmit(uint8_t byte) {
    byte = spi2_transmit_bit(byte);
    byte = spi2_transmit_bit(byte);
    byte = spi2_transmit_bit(byte);
    byte = spi2_transmit_bit(byte);
    byte = spi2_transmit_bit(byte);
    byte = spi2_transmit_bit(byte);
    byte = spi2_transmit_bit(byte);
    spi2_transmit_bit(byte);
}

__attribute__((optimize("O2"))) uint8_t spi2_receive(void) {
    uint8_t byte = 0;
    byte = spi2_receive_bit(byte);
    byte = spi2_receive_bit(byte);
    byte = spi2_receive_bit(byte);
    byte = spi2_receive_bit(byte);
    byte = spi2_receive_bit(byte);
    byte = spi2_receive_bit(byte);
    byte = spi2_receive_bit(byte);
    return spi2_receive_bit(byte);
}
