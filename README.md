# ATmega32 Digital Clock & Stopwatch

![MCU](https://img.shields.io/badge/MCU-ATmega32-orange)
![Language](https://img.shields.io/badge/language-C99-blue)
![Toolchain](https://img.shields.io/badge/toolchain-avr--gcc%20%2B%20make-lightgrey)
![License](https://img.shields.io/badge/license-MIT-green)

Bare-metal firmware for an ATmega32 that runs as either a **count-up stopwatch**
or a **count-down timer**, showing hours, minutes and seconds across six
multiplexed seven-segment displays. Written directly against the hardware
registers — no Arduino core, no HAL.

A complete Proteus simulation is included, so the whole thing can be run
without building the circuit.

**Flash: 1550 bytes (4.7%) · SRAM: 8 bytes (0.4%)** — built with `-Os`, zero
warnings under `-Wall -Wextra -Wpedantic -Wshadow -Wundef -Wstrict-prototypes`.

---

## What it does

- **Count-up mode** — runs 00:00:00 → 23:59:59 and rolls over.
- **Count-down mode** — set a time with the adjust buttons, count to zero, and
  a buzzer sounds on arrival.
- **Reset / pause / resume** on external interrupts, so they respond instantly
  regardless of what the main loop is doing.
- **Pause preserves sub-second position** — the Timer1 count is saved on pause
  and restored on resume, so a pause at 1.7 s into a second resumes at 1.7 s
  rather than restarting the second.
- **Manual time setting** — seven buttons to increment and decrement each
  field independently, plus a mode toggle. Two LEDs show the active direction.

---

## Hardware

Target: **ATmega32 @ 16 MHz** (external crystal).

### Display

| Signal | Pins | Notes |
|--------|------|-------|
| BCD data | `PC0–PC3` | Drives one 7447 BCD-to-seven-segment decoder |
| Digit enables | `PA0–PA5` | `PA0` = hours tens … `PA5` = seconds ones |

All six digits share the single decoder and are lit one at a time for 10 µs
each; persistence of vision makes them appear continuously on.

### Buttons

| Button | Pin | Trigger | Pull |
|--------|-----|---------|------|
| Reset | `PD2` (INT0) | Falling edge | Internal pull-up |
| Pause | `PD3` (INT1) | **Rising** edge | External pull-down |
| Resume | `PB2` (INT2) | Falling edge | Internal pull-up |
| Mode toggle | `PB7` | Polled | Internal pull-up |
| Inc / dec hours | `PB1` / `PB0` | Polled | Internal pull-up |
| Inc / dec minutes | `PB4` / `PB3` | Polled | Internal pull-up |
| Inc / dec seconds | `PB6` / `PB5` | Polled | Internal pull-up |

Pause is the odd one out on purpose: it sits behind an external pull-down and
is wired to Vcc, so its press is a rising edge, while the other two are wired
to ground behind internal pull-ups and press low.

### Indicators

| Output | Pin |
|--------|-----|
| Buzzer | `PD0` |
| Count-up LED | `PD4` |
| Count-down LED | `PD5` |

---

## Timing

Timer1 runs in **CTC mode** with a **/1024** prescaler:

```
16 000 000 Hz / 1024   = 15 625 timer ticks per second
OCR1A = 15 625 − 1     = 15 624
```

CTC clears the counter on compare match, so the interrupt period is set by
`OCR1A` rather than by the counter width. That gives an exact 1 Hz tick with
no software correction — the reason for choosing CTC over normal overflow mode
here.

`OCR1A` is computed from `F_CPU` in `config.h`, so changing the crystal only
means changing one `-DF_CPU=` on the command line.

---

## Build

Requires `avr-gcc`, `avr-libc` and `make`.

```bash
git clone https://github.com/AbdelrahmanElsebaei/atmega32-digital-clock-stopwatch.git
cd atmega32-digital-clock-stopwatch

make            # build build/stopwatch.hex and report size
make size       # flash / RAM usage
make lss        # annotated disassembly listing
make clean

make flash PROGRAMMER=usbasp PORT=usb    # program a real device
```

Different chip or crystal:

```bash
make MCU=atmega16 F_CPU=8000000UL
```

### Simulating

Open `simulation/atmega32-stopwatch.pdsprj` in Proteus and point the ATmega32's
program file at `build/stopwatch.hex`.

---

## Project layout

```
.
├── include/
│   ├── config.h       All pin assignments, clock and timing constants
│   ├── stopwatch.h    Time model API
│   ├── display.h      Seven-segment driver API
│   └── buttons.h      Polled button API
├── src/
│   ├── main.c         Init, ISRs, main loop
│   ├── stopwatch.c    Pure time arithmetic — no hardware access
│   ├── display.c      Digit multiplexing
│   └── buttons.c      Debounce and scanning
├── simulation/
│   └── atmega32-stopwatch.pdsprj
├── Makefile
├── LICENSE
└── README.md
```

`stopwatch.c` includes no AVR header at all. The counting, rollover and
field-adjustment rules are ordinary C operating on a struct, which means that
layer can be compiled and exercised on a host PC — the fiddly parts (23:59:59
rollover, borrowing across an hour boundary during count-down, wrapping a
field without carrying into the next) are testable without a microcontroller
or a simulator.

Everything board-specific is confined to `config.h`. Rewiring the display or
moving a button is a one-file change.

---

## Design notes

**`volatile` on interrupt-shared state.** The time fields are written by
`TIMER1_COMPA_vect` and read by the main loop. Without `volatile` the compiler
is entitled to prove that nothing *in the loop* writes them and keep them in
registers — the display then freezes on the startup value while the interrupt
updates memory nobody re-reads. This is the single most common bug in AVR
code that appears to work at `-O0` and breaks at `-Os`.

**16-bit register, 16-bit variable.** The saved Timer1 count is `uint16_t`,
matching `TCNT1`. Storing it in an 8-bit variable silently discards the high
byte, so a pause more than 255 ticks (~16 ms) into a second would resume from
the wrong place. Both accesses happen inside interrupt handlers, where the
global interrupt flag is already clear, so the two-byte transfer cannot be
split by another interrupt and needs no explicit atomic block.

**No definitions in headers.** State is declared in the translation unit that
owns it rather than defined in a header, which would emit a copy in every
`.c` that included it — a multiple-definition link error as soon as the
project grows past one source file.

**Constant tables in flash.** The digit-pin and button lookup tables are
`PROGMEM`. On AVR a plain `const` array is still copied into SRAM at startup;
moving both tables to flash brought SRAM use from 38 bytes back down to 8.

**Port writes are masked.** The BCD nibble is masked to `PC0–PC3` before it
reaches `PORTC`, so the upper four bits — which belong to other circuitry —
are never disturbed as a side effect of writing a digit.

**Display stays alive during blocking waits.** Holding an adjust button spins
until release; that spin calls the refresh routine, so the display keeps
scanning instead of going dark for as long as the user's finger is down.

---

## Known trade-offs

- Debouncing uses a blocking `_delay_ms(30)`. It's simple and adequate here,
  but it stalls multiplexing for 30 ms on each press, which is briefly visible
  as a flicker. A timer-sampled state machine would remove that.
- The alarm is a steady buzzer level rather than a driven tone; a PWM output
  on Timer0 would give an audible frequency instead.

---

## License

MIT — see [LICENSE](LICENSE).
