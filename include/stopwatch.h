/**
 * @file    stopwatch.h
 * @brief   Time model for the clock / stopwatch.
 *
 * This module is deliberately free of any AVR header: it is pure arithmetic
 * on a time value, which means it can be compiled and exercised on a host PC
 * without the microcontroller. All state lives in a StopwatchState the caller
 * owns, rather than in file-scope globals.
 */
#ifndef STOPWATCH_H_
#define STOPWATCH_H_

#include <stdbool.h>
#include <stdint.h>

/** Counting direction. */
typedef enum {
    STOPWATCH_COUNT_UP = 0,
    STOPWATCH_COUNT_DOWN
} StopwatchMode;

/** Which field an adjustment applies to. */
typedef enum {
    FIELD_SECONDS = 0,
    FIELD_MINUTES,
    FIELD_HOURS
} StopwatchField;

/**
 * Complete state of the stopwatch.
 *
 * Marked volatile at the point of declaration in main.c because these fields
 * are written by interrupt handlers and read by the main loop.
 */
typedef struct {
    uint8_t       seconds;  /**< 0-59  */
    uint8_t       minutes;  /**< 0-59  */
    uint8_t       hours;    /**< 0-23  */
    bool          paused;
    StopwatchMode mode;
} StopwatchState;

/** Reset to 00:00:00, running, counting up. */
void stopwatch_init(volatile StopwatchState *state);

/** Set the time back to 00:00:00 without changing mode or paused state. */
void stopwatch_clear(volatile StopwatchState *state);

/**
 * Advance the model by one second in whichever direction @p state is set to.
 *
 * @return true when a count-down run has just reached 00:00:00, which is the
 *         caller's cue to sound the alarm. Always false when counting up.
 */
bool stopwatch_tick(volatile StopwatchState *state);

/** @return true when the time reads 00:00:00. */
bool stopwatch_is_zero(const volatile StopwatchState *state);

/** Flip between count-up and count-down. */
void stopwatch_toggle_mode(volatile StopwatchState *state);

/**
 * Add @p delta (+1 or -1) to one field, wrapping within its own range and
 * without carrying into the next field. This matches the manual set-time
 * buttons, where nudging seconds past 59 should roll to 0 rather than bump
 * the minutes.
 */
void stopwatch_adjust(volatile StopwatchState *state,
                      StopwatchField field,
                      int8_t delta);

#endif /* STOPWATCH_H_ */
