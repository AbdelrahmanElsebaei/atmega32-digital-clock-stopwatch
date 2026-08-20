/**
 * @file    stopwatch.c
 * @brief   Pure time arithmetic - no hardware access, no I/O.
 */
#include "stopwatch.h"

#define SECONDS_PER_MINUTE 60U
#define MINUTES_PER_HOUR   60U
#define HOURS_PER_DAY      24U

void stopwatch_init(volatile StopwatchState *state)
{
    state->seconds = 0;
    state->minutes = 0;
    state->hours   = 0;
    state->paused  = false;
    state->mode    = STOPWATCH_COUNT_UP;
}

void stopwatch_clear(volatile StopwatchState *state)
{
    state->seconds = 0;
    state->minutes = 0;
    state->hours   = 0;
}

bool stopwatch_is_zero(const volatile StopwatchState *state)
{
    return (state->seconds == 0) && (state->minutes == 0) && (state->hours == 0);
}

void stopwatch_toggle_mode(volatile StopwatchState *state)
{
    state->mode = (state->mode == STOPWATCH_COUNT_UP) ? STOPWATCH_COUNT_DOWN
                                                      : STOPWATCH_COUNT_UP;
}

/** One second forward, rolling over at 24:00:00. */
static void tick_up(volatile StopwatchState *state)
{
    if (++state->seconds < SECONDS_PER_MINUTE) {
        return;
    }
    state->seconds = 0;

    if (++state->minutes < MINUTES_PER_HOUR) {
        return;
    }
    state->minutes = 0;

    if (++state->hours >= HOURS_PER_DAY) {
        state->hours = 0;
    }
}

/** One second backward. @return true if this tick landed on 00:00:00. */
static bool tick_down(volatile StopwatchState *state)
{
    if (stopwatch_is_zero(state)) {
        return true;   /* already finished; nothing left to borrow from */
    }

    if (state->seconds > 0) {
        state->seconds--;
    } else if (state->minutes > 0) {
        state->minutes--;
        state->seconds = SECONDS_PER_MINUTE - 1;
    } else {
        state->hours--;
        state->minutes = MINUTES_PER_HOUR - 1;
        state->seconds = SECONDS_PER_MINUTE - 1;
    }

    return stopwatch_is_zero(state);
}

bool stopwatch_tick(volatile StopwatchState *state)
{
    if (state->paused) {
        return false;
    }

    if (state->mode == STOPWATCH_COUNT_UP) {
        tick_up(state);
        return false;
    }

    return tick_down(state);
}

void stopwatch_adjust(volatile StopwatchState *state,
                      StopwatchField field,
                      int8_t delta)
{
    /* Pick the field and its modulus, then apply the same wrap to all three
       rather than repeating the +1/-1 boundary logic six times. */
    volatile uint8_t *target;
    uint8_t           modulus;

    switch (field) {
    case FIELD_SECONDS: target = &state->seconds; modulus = SECONDS_PER_MINUTE; break;
    case FIELD_MINUTES: target = &state->minutes; modulus = MINUTES_PER_HOUR;   break;
    case FIELD_HOURS:   target = &state->hours;   modulus = HOURS_PER_DAY;      break;
    default:            return;
    }

    if (delta > 0) {
        *target = (uint8_t)((*target + 1U) % modulus);
    } else if (delta < 0) {
        *target = (uint8_t)((*target + modulus - 1U) % modulus);
    }
}
