/**
 * @file    buttons.c
 * @brief   Debounced polling of the seven set-time buttons.
 */
#include "buttons.h"
#include "config.h"
#include "display.h"

#include <stddef.h>
#include <string.h>

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <util/delay.h>

/** One polled button: the pin to watch and what it does when pressed. */
typedef struct {
    uint8_t        pin;
    StopwatchField field;
    int8_t         delta;
} AdjustButton;

/* In PROGMEM for the same reason as DIGIT_PINS: constant, never written. */
static const AdjustButton ADJUST_BUTTONS[] PROGMEM = {
    { BTN_INC_SECONDS, FIELD_SECONDS, +1 },
    { BTN_DEC_SECONDS, FIELD_SECONDS, -1 },
    { BTN_INC_MINUTES, FIELD_MINUTES, +1 },
    { BTN_DEC_MINUTES, FIELD_MINUTES, -1 },
    { BTN_INC_HOURS,   FIELD_HOURS,   +1 },
    { BTN_DEC_HOURS,   FIELD_HOURS,   -1 }
};

#define ADJUST_BUTTON_COUNT (sizeof ADJUST_BUTTONS / sizeof ADJUST_BUTTONS[0])

void buttons_init(void)
{
    DDRB  = 0x00;   /* every PORTB pin an input   */
    PORTB = 0xFF;   /* with its internal pull-up  */
}

/**
 * Confirm a press has settled.
 *
 * A mechanical contact chatters for a few milliseconds, so one reading can
 * catch either level. Sampling again after DEBOUNCE_MS rejects the bounce
 * without needing a second timer.
 */
static bool press_confirmed(uint8_t pin)
{
    if (BIT_IS_CLEAR(BTN_PORT_IN, pin)) {   /* active low */
        _delay_ms(DEBOUNCE_MS);
        return BIT_IS_CLEAR(BTN_PORT_IN, pin);
    }
    return false;
}

/**
 * Block until the button comes back up, so one press counts once.
 *
 * The display is refreshed throughout: a plain spin would blank all six
 * digits for as long as the user held the button down.
 */
static void wait_for_release(uint8_t pin, const volatile StopwatchState *state)
{
    while (BIT_IS_CLEAR(BTN_PORT_IN, pin)) {
        display_refresh(state);
    }
}

void buttons_poll(volatile StopwatchState *state,
                  void (*on_mode_change)(volatile StopwatchState *state),
                  void (*on_any_press)(void))
{
    if (press_confirmed(BTN_MODE_TOGGLE)) {
        if (on_any_press != NULL) {
            on_any_press();
        }
        stopwatch_toggle_mode(state);
        if (on_mode_change != NULL) {
            on_mode_change(state);
        }
        wait_for_release(BTN_MODE_TOGGLE, state);
    }

    for (uint8_t i = 0; i < ADJUST_BUTTON_COUNT; i++) {
        AdjustButton button;
        memcpy_P(&button, &ADJUST_BUTTONS[i], sizeof button);

        if (press_confirmed(button.pin)) {
            if (on_any_press != NULL) {
                on_any_press();
            }
            stopwatch_adjust(state, button.field, button.delta);
            wait_for_release(button.pin, state);
        }
    }
}
