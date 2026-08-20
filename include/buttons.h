/**
 * @file    buttons.h
 * @brief   Polled set-time buttons on PORTB.
 *
 * The three transport controls (reset / pause / resume) are interrupt-driven
 * and live in main.c. The seven buttons here only adjust displayed values, so
 * polling them once per main-loop pass is responsive enough and keeps them
 * out of interrupt context.
 */
#ifndef BUTTONS_H_
#define BUTTONS_H_

#include "stopwatch.h"

/** Configure PORTB as inputs with internal pull-ups. */
void buttons_init(void);

/**
 * Scan every polled button once and apply its effect to @p state.
 *
 * @param on_mode_change  Called after the mode toggles, so the caller can
 *                        update the mode indicator LEDs. May be NULL.
 * @param on_any_press    Called on any accepted press, used to silence the
 *                        alarm. May be NULL.
 */
void buttons_poll(volatile StopwatchState *state,
                  void (*on_mode_change)(volatile StopwatchState *state),
                  void (*on_any_press)(void));

#endif /* BUTTONS_H_ */
