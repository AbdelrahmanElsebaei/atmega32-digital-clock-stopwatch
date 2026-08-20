/**
 * @file    main.c
 * @brief   ATmega32 digital clock / stopwatch - initialisation, interrupt
 *          handlers and the main loop.
 *
 * Timing comes from Timer1 in CTC mode at exactly 1 Hz. The main loop does
 * nothing but refresh the display and scan the set-time buttons; every event
 * that has to be caught the instant it happens - the one-second tick, reset,
 * pause and resume - arrives as an interrupt.
 */
#include "buttons.h"
#include "config.h"
#include "display.h"
#include "stopwatch.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <stddef.h>

/*--------------------------------------------------------------------------*/
/* Shared state                                                             */
/*--------------------------------------------------------------------------*/

/**
 * The one piece of state shared between interrupt context and the main loop.
 *
 * `volatile` is load-bearing: without it the compiler is entitled to keep
 * these fields in registers across the main loop, having proved to itself
 * that nothing in the loop writes them. The display would then freeze on the
 * time it read at startup while the timer interrupt updated memory nobody
 * ever re-read.
 */
static volatile StopwatchState g_state;

/**
 * Timer1 count captured when the user pauses, so resuming continues from
 * part-way through a second instead of restarting it.
 *
 * TCNT1 is a 16-bit register and this must match its width. Only ever touched
 * from interrupt handlers, where the global interrupt flag is already clear,
 * so the two-byte access cannot be split by another interrupt.
 */
static volatile uint16_t g_paused_ticks;

/*--------------------------------------------------------------------------*/
/* Indicators                                                               */
/*--------------------------------------------------------------------------*/

static void buzzer_off(void)
{
    CLEAR_BIT(BUZZER_PORT, BUZZER_PIN);
}

static void buzzer_on(void)
{
    SET_BIT(BUZZER_PORT, BUZZER_PIN);
}

/** Light the LED matching the current direction. */
static void update_mode_leds(volatile StopwatchState *state)
{
    if (state->mode == STOPWATCH_COUNT_UP) {
        SET_BIT(LED_PORT, LED_COUNT_UP);
        CLEAR_BIT(LED_PORT, LED_COUNT_DOWN);
    } else {
        CLEAR_BIT(LED_PORT, LED_COUNT_UP);
        SET_BIT(LED_PORT, LED_COUNT_DOWN);
    }
}

/*--------------------------------------------------------------------------*/
/* Interrupt handlers                                                       */
/*--------------------------------------------------------------------------*/

/** One-second tick from Timer1 compare match A. */
ISR(TIMER1_COMPA_vect)
{
    if (stopwatch_tick(&g_state)) {
        /* Count-down reached zero: sound the alarm and stop there. */
        buzzer_on();
        g_state.paused = true;
    }
}

/** INT0 - reset button, internal pull-up, falling edge. */
ISR(INT0_vect)
{
    stopwatch_clear(&g_state);
    TCNT1          = 0;
    g_paused_ticks = 0;
    buzzer_off();

    /* A fresh count-down starts at zero, which would instantly re-trigger the
       alarm, so leave it held until the user sets a time and resumes. */
    if (g_state.mode == STOPWATCH_COUNT_DOWN) {
        g_state.paused = true;
    }
}

/** INT1 - pause button. External pull-down, so the press is a RISING edge. */
ISR(INT1_vect)
{
    if (!g_state.paused) {
        g_paused_ticks = TCNT1;
        g_state.paused = true;
    }
    buzzer_off();
}

/** INT2 - resume button, internal pull-up, falling edge. */
ISR(INT2_vect)
{
    if (g_state.paused) {
        TCNT1          = g_paused_ticks;
        g_state.paused = false;

        /* Refuse to resume a count-down that is already at 00:00:00. */
        if (g_state.mode == STOPWATCH_COUNT_DOWN && stopwatch_is_zero(&g_state)) {
            g_state.paused = true;
        }
    }
    buzzer_off();
}

/*--------------------------------------------------------------------------*/
/* Initialisation                                                           */
/*--------------------------------------------------------------------------*/

static void indicators_init(void)
{
    SET_BIT(BUZZER_DDR, BUZZER_PIN);
    SET_BIT(LED_DDR, LED_COUNT_UP);
    SET_BIT(LED_DDR, LED_COUNT_DOWN);

    buzzer_off();
    update_mode_leds(&g_state);
}

/**
 * Enable the three external interrupts.
 *
 * Reset and resume sit behind internal pull-ups and are wired to ground, so
 * a press pulls the pin low - a falling edge. Pause uses an external
 * pull-down and is wired to Vcc, so its press is a rising edge instead.
 */
static void external_interrupts_init(void)
{
    /* INT0 (PD2): input, internal pull-up, falling edge. */
    CLEAR_BIT(BTN_RESET_DDR, BTN_RESET_PIN);
    SET_BIT(BTN_RESET_PORT, BTN_RESET_PIN);
    SET_BIT(MCUCR, ISC01);
    CLEAR_BIT(MCUCR, ISC00);
    SET_BIT(GICR, INT0);

    /* INT1 (PD3): input, external pull-down, rising edge. */
    CLEAR_BIT(BTN_PAUSE_DDR, BTN_PAUSE_PIN);
    SET_BIT(MCUCR, ISC11);
    SET_BIT(MCUCR, ISC10);
    SET_BIT(GICR, INT1);

    /* INT2 (PB2): input, internal pull-up (set by buttons_init), falling
       edge. INT2 is edge-only and selected by a single bit in MCUCSR. */
    CLEAR_BIT(BTN_RESUME_DDR, BTN_RESUME_PIN);
    CLEAR_BIT(MCUCSR, ISC2);
    SET_BIT(GICR, INT2);
}

/**
 * Timer1 in CTC mode, prescaler 1024, compare match once per second.
 *
 * CTC (rather than plain overflow) means the period is set by OCR1A instead
 * of the counter width, so the tick is exact and needs no software fudge.
 */
static void timer1_init(void)
{
    TCNT1  = 0;
    OCR1A  = TIMER1_COMPARE_1HZ;                /* 15624 at 16 MHz */
    TCCR1B = (uint8_t)((1 << WGM12) |           /* CTC, TOP = OCR1A */
                       (1 << CS12) | (1 << CS10)); /* clk/1024      */
    SET_BIT(TIMSK, OCIE1A);
}

/*--------------------------------------------------------------------------*/
/* Entry point                                                              */
/*--------------------------------------------------------------------------*/

int main(void)
{
    stopwatch_init(&g_state);

    display_init();
    buttons_init();            /* PORTB pull-ups; must precede INT2 setup */
    indicators_init();
    external_interrupts_init();
    timer1_init();

    sei();                     /* global interrupt enable */

    for (;;) {
        display_refresh(&g_state);
        buttons_poll(&g_state, update_mode_leds, buzzer_off);
    }
}
