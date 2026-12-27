---
icon: lucide/circuit-board
---

# PTSA MCB Rev A/B

An example for one board: cellular updates, with the board's own buttons, LEDs, modem power and screen.

## Set it up

--8<-- "includes/tracegale-needs.md"

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 3_Board_specific > PTSA_MCB_Rev_AB**.

    ![The File menu, with the example PTSA_MCB_Rev_AB marked](../assets/ptsa/example.png){ .shot width="640" }

1. Choose **File > Save As**. Until then it is only a temporary copy.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

--8<-- "includes/tracegale-get-token.md"

--8<-- "includes/tracegale-add-token.md"

--8<-- "includes/tracegale-upload.md"

</div>

??? example "Next: send an update from the IDE, with one click"

    <div class="steps" markdown>

    --8<-- "includes/tracegale-send.md"

    </div>

## What it does

| Part | Teensy pin | Net in the schematic | In the example |
| --- | --- | --- | --- |
| Button | 2 | `BUTTON_0` | Checks for an update now |
| Button | 3 | `BUTTON_1` | Yours: it counts the presses |
| LED | 33 | `LED_MODE` | Blinks while the sketch runs |
| LED | 37 | `LED_RTC_GPS` | One blink for each check-in, and blinks on during a download |
| Modem | 28, 29 | `SIM_UART_RX7`, `SIM_UART_TX7` | `Serial7` |
| Modem power | 23 | `SIM_PWR` | LOW for 5 seconds when the modem hangs |
| Screen, SH1106 | 18, 19 | `SDA`, `SCL` | Firmware version, serial number, status and download. May be missing |

!!! warning "Teensy pins are not the numbers in the schematic's symbol"

    The symbol and the headers J40 and J46 count positions. Position 4 of the symbol is Teensy pin **2**, for example. Use
    the number at the start of the pin's name: `2_OUT2` is pin 2.

## Make it yours

- **Pins:** all in one block at the top of the sketch. What else the board has is [below](#not-used-by-the-example).
- **Your code:** in `loop()`, where the comment says so. What must also go on during a check-in belongs in `run_background_tasks()`, which
  must be quick and must not use the modem.
- **The screen:** `screen_print(4, "%.1f mm", rain)` sets one of 8 lines of 21 characters. The code is in the tab `screen.h`.
- **Testing crash reports:** with `#define CRASH_TEST 1`, the 10th press of your button crashes the board, like
  [exercise 8](../exercises/8-crash.md). Set it back to `0` for a real version: then that code is not in the firmware.

## Not used by the example

| Net | Teensy pin |
| --- | --- |
| `BUTTON_2`, `BUTTON_3` | 4, 5 |
| `LED_STATUS`, `LED_RTC_BSN` | 13, 36 |
| `SWITCH_MODE`, `SWITCH_DOOR` | 32, 40 |
| `RESET_PIN` | 6 |
| `RAINFALL_PIN` | 41 |
| `FREQ_COUNTER_CH1`, `FREQ_COUNTER_CH2` | 9, 22 |
| `RELAY_WARNING_POST` | 11 |
| SDI-12: `SDI_TX1`, `SDI_RX1` | 0, 1 |
| ESP, `Serial2` (RX, TX) | 7, 8 |
| CB, `Serial3` (RX, TX) | 30, 31 |
| RS485, `Serial4` (RX, TX) | 16, 17 |
| RS232, `Serial5` (RX, TX) | 21, 20 |
| `UART_RX6`, `UART_TX6`, `Serial6` | 25, 24 |
| VHF, `Serial8` (RX, TX) | 34, 35 |
| `SPI1` (MOSI, CLK, CS, MISO) | 26, 27, 38, 39 |
| `MQS_WP_RIGHT`, `MQS_WP_LEFT` | 10, 12 |
| S/PDIF (out, in) | 14, 15 |
