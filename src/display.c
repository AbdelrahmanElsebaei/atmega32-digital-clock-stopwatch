/**
 * @file    display.c
 * @brief   Time-multiplexed driver for six digits behind one BCD decoder.
 *
 * The six displays share a single 7447 decoder on PC0-PC3. Each digit's
 * common line is enabled in turn for DISPLAY_REFRESH_US, so at any instant
 * exactly one digit is lit and the decoder only ever has to hold one value.
 */
#include "display.h"
#include "config.h"

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <util/delay.h>

/**
 * Digit enable pins, most- to least-significant.
 *
 * Held in PROGMEM: on this AVR a plain `const` array is still copied into
 * SRAM at startup, and on a part with 2 KB of RAM a constant table has no
 * business living there.
 */
static const uint8_t DIGIT_PINS[6] PROGMEM = {
    DIGIT_HOURS_TENS,   DIGIT_HOURS_ONES,
    DIGIT_MINUTES_TENS, DIGIT_MINUTES_ONES,
    DIGIT_SECONDS_TENS, DIGIT_SECONDS_ONES
};

void display_init(void)
{
    SEGMENT_DDR |= SEGMENT_MASK;   /* PC0-PC3 out; PC4-PC7 left alone */
    ENABLE_DDR  |= ENABLE_MASK;    /* PA0-PA5 out                     */

    SEGMENT_PORT &= (uint8_t)~SEGMENT_MASK;
    ENABLE_PORT  &= (uint8_t)~ENABLE_MASK;
}

/**
 * Drive one digit for DISPLAY_REFRESH_US, then blank it.
 *
 * The BCD value is masked to the low nibble before it reaches the port, so
 * the upper four bits of PORTC - which are not ours to touch - keep their
 * state instead of having their pull-ups switched on as a side effect.
 */
static void show_digit(uint8_t enable_pin, uint8_t value)
{
    SEGMENT_PORT = (uint8_t)((SEGMENT_PORT & ~SEGMENT_MASK) | (value & SEGMENT_MASK));

    SET_BIT(ENABLE_PORT, enable_pin);
    _delay_us(DISPLAY_REFRESH_US);
    CLEAR_BIT(ENABLE_PORT, enable_pin);
}

void display_refresh(const volatile StopwatchState *state)
{
    /* Snapshot once. Reading the volatile fields repeatedly could tear the
       displayed time across a timer interrupt and show, say, 01:59:00 as
       01:00:00 for one frame. */
    const uint8_t hours   = state->hours;
    const uint8_t minutes = state->minutes;
    const uint8_t seconds = state->seconds;

    const uint8_t digits[6] = {
        (uint8_t)(hours   / 10U), (uint8_t)(hours   % 10U),
        (uint8_t)(minutes / 10U), (uint8_t)(minutes % 10U),
        (uint8_t)(seconds / 10U), (uint8_t)(seconds % 10U)
    };

    for (uint8_t i = 0; i < 6; i++) {
        show_digit(pgm_read_byte(&DIGIT_PINS[i]), digits[i]);
    }
}
