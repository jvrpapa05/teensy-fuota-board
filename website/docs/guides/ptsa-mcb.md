---
icon: lucide/circuit-board
---

# PTSA MCB Rev A/B

An example for one board: updates over 4G, with the board's own buttons, LEDs, modem power and screen.

**Start from Examples > 01.FUOTA > 3_Board_specific > PTSA_MCB_Rev_AB.** Set it up like
[03_tracegale_sim7600](tracegale.md).

## What it does

| Part | Teensy pin | Net in the schematic | In the example |
| --- | --- | --- | --- |
| Button | 2 | `BUTTON_0` | Checks for an update now |
| Button | 3 | `BUTTON_1` | Yours: it counts the presses |
| LED | 13 | `LED_STATUS` | Blinks while the sketch runs |
| LED | 33 | `LED_MODE` | Blinks fast during a download |
| LED | 36 | `LED_RTC_BSN` | On when the last check-in worked |
| LED | 37 | `LED_RTC_GPS` | On when the modem answers |
| Modem | 28, 29 | `SIM_UART_RX7`, `SIM_UART_TX7` | `Serial7` |
| Modem power | 23 | `SIM_PWR` | LOW for 5 seconds when the modem hangs |
| Screen, SH1106 | 18, 19 | `SDA`, `SCL` | Firmware version, serial number, status and download. May be missing |

!!! warning "Teensy pins are not the numbers in the schematic's symbol"

    The symbol and the headers J40 and J46 count positions. Position 4 of the symbol is Teensy pin **2**, for example. Use
    the number at the start of the pin's name: `2_OUT2` is pin 2.

## Make it yours

- **Pins:** all in one block at the top of the sketch, with a list of what else the board has.
- **Your code:** in `loop()`, where the comment says so. What must also go on during a check-in belongs in `serviceBoard()`, which
  must be quick and must not use the modem.
- **The screen:** `screen.setLine(3, "%.1f mm", rain)` sets one of 8 lines of 21 characters. The code is in the tab `screen.h`.
