/**
 * @file    config.h
 * @brief   Hardware configuration for the ATmega32 digital clock / stopwatch.
 *
 * Every board-specific fact lives here: pin assignments, clock speed and the
 * derived Timer1 reload value. Porting to a different wiring or a different
 * crystal means editing this file only.
 */
#ifndef CONFIG_H_
#define CONFIG_H_

/*--------------------------------------------------------------------------*/
/* Clock                                                                    */
/*--------------------------------------------------------------------------*/

/* F_CPU is supplied by the Makefile (-DF_CPU=16000000UL). The fallback here
   only exists so an editor's index can resolve <util/delay.h>. */
#ifndef F_CPU
#  define F_CPU 16000000UL
#endif

/** Timer1 prescaler selected by CS12:CS10 = 101. */
#define TIMER1_PRESCALER 1024UL

/**
 * CTC compare value for a 1 Hz interrupt.
 * 16 MHz / 1024 = 15625 ticks per second, and CTC fires after OCR1A + 1
 * ticks, so OCR1A = 15624.
 */
#define TIMER1_COMPARE_1HZ ((uint16_t)((F_CPU / TIMER1_PRESCALER) - 1UL))

/*--------------------------------------------------------------------------*/
/* Seven-segment display                                                    */
/*--------------------------------------------------------------------------*/

/* PC0-PC3 drive a 7447 BCD-to-seven-segment decoder. PC4-PC7 are untouched. */
#define SEGMENT_PORT PORTC
#define SEGMENT_DDR  DDRC
#define SEGMENT_MASK 0x0F

/* PA0-PA5 are the common-anode digit enables, one per digit. */
#define ENABLE_PORT PORTA
#define ENABLE_DDR  DDRA
#define ENABLE_MASK 0x3F

/* Digit enable pins, left to right as the user reads the display. */
#define DIGIT_HOURS_TENS     PA0
#define DIGIT_HOURS_ONES     PA1
#define DIGIT_MINUTES_TENS   PA2
#define DIGIT_MINUTES_ONES   PA3
#define DIGIT_SECONDS_TENS   PA4
#define DIGIT_SECONDS_ONES   PA5

/** How long each digit stays lit during multiplexing, in microseconds. */
#define DISPLAY_REFRESH_US 10

/*--------------------------------------------------------------------------*/
/* Interrupt-driven buttons                                                 */
/*--------------------------------------------------------------------------*/

/* INT0 - reset. Internal pull-up, so the press is a falling edge. */
#define BTN_RESET_DDR   DDRD
#define BTN_RESET_PORT  PORTD
#define BTN_RESET_PIN   PD2

/* INT1 - pause. External pull-DOWN resistor, so the press is a RISING edge.
   This asymmetry is deliberate and matches the assignment's wiring spec. */
#define BTN_PAUSE_DDR   DDRD
#define BTN_PAUSE_PIN   PD3

/* INT2 - resume. Internal pull-up, so the press is a falling edge. */
#define BTN_RESUME_DDR  DDRB
#define BTN_RESUME_PORT PORTB
#define BTN_RESUME_PIN  PB2

/*--------------------------------------------------------------------------*/
/* Polled buttons - all on PORTB with internal pull-ups, active low         */
/*--------------------------------------------------------------------------*/

#define BTN_PORT_IN         PINB
#define BTN_MODE_TOGGLE     PB7
#define BTN_DEC_HOURS       PB0
#define BTN_INC_HOURS       PB1
#define BTN_DEC_MINUTES     PB3
#define BTN_INC_MINUTES     PB4
#define BTN_DEC_SECONDS     PB5
#define BTN_INC_SECONDS     PB6

/** Contact-bounce settling time in milliseconds. */
#define DEBOUNCE_MS 30

/*--------------------------------------------------------------------------*/
/* Indicators                                                               */
/*--------------------------------------------------------------------------*/

#define BUZZER_DDR      DDRD
#define BUZZER_PORT     PORTD
#define BUZZER_PIN      PD0

#define LED_DDR         DDRD
#define LED_PORT        PORTD
#define LED_COUNT_UP    PD4
#define LED_COUNT_DOWN  PD5

/*--------------------------------------------------------------------------*/
/* Bit manipulation                                                         */
/*--------------------------------------------------------------------------*/

#define SET_BIT(REG, BIT)       ((REG) |= (uint8_t)(1U << (BIT)))
#define CLEAR_BIT(REG, BIT)     ((REG) &= (uint8_t)~(1U << (BIT)))
#define TOGGLE_BIT(REG, BIT)    ((REG) ^= (uint8_t)(1U << (BIT)))
#define BIT_IS_SET(REG, BIT)    (((REG) & (uint8_t)(1U << (BIT))) != 0)
#define BIT_IS_CLEAR(REG, BIT)  (((REG) & (uint8_t)(1U << (BIT))) == 0)

#endif /* CONFIG_H_ */
