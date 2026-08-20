/**
 * @file    display.h
 * @brief   Six-digit multiplexed seven-segment output.
 */
#ifndef DISPLAY_H_
#define DISPLAY_H_

#include "stopwatch.h"

/** Configure the segment and digit-enable pins as outputs. */
void display_init(void);

/**
 * Light all six digits once, one at a time.
 *
 * Only a single digit is enabled at any instant; persistence of vision does
 * the rest. Call this continuously from the main loop - one call is a single
 * pass, not a self-sustaining refresh.
 */
void display_refresh(const volatile StopwatchState *state);

#endif /* DISPLAY_H_ */
