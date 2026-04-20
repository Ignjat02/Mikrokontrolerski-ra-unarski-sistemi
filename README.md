# MSP430-Stopwatch

## Project Overview

Digital stopwatch implementation using MSP430 microcontroller with a seven-segment display. Features start/stop, reset, and time-saving functionality.

## Features

-  Stopwatch timer (0-59 seconds)
-  Start/Stop button
-  Reset function
-  Save time values
-  Review saved times

## Hardware

- **Microcontroller:** MSP430
- **Display:** 7-Segment LED (2 digits, multiplexed)
- **Buttons:** 4 control buttons
- **Timers:** TA0 (display), TB0 (counting)


## How It Works

- TB0 Timer counts up every ~50ms
- TA0 Timer multiplexes the display every ~5ms
- Resets automatically at 59 seconds
- Saved times stored in dynamic memory

## Main Functions

- `display()` - Converts number to BCD and updates display
- `list_maker()` - Saves current time value
- `CCR0ISR()` - Multiplexes display digits
- `TB0_ISR()` - Increments timer counter
- `P1ISR()` / `P2ISR()` - Button interrupt handlers

## Files

- **main.c** - Main stopwatch code and interrupts
- **function.h/c** - LED display control functions


**Status:** ✅ Fully functional
