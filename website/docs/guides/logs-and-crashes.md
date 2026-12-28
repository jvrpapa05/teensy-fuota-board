---
icon: lucide/bug
---

# Logs and crashes

A sketch with [Tracegale](tracegale.md) sends both at its next check-in.

## Logs

``` c
LOG_ERR("SD card failed: %d", error);
LOG_WRN("rain gauge slow: %d ms", milliseconds);
LOG_INF("sensor started");
LOG_DBG("raw value %d", value);
```

Each shows on the Serial Monitor right away, and in the web app after the next check-in. `LOG_DBG` is only sent
[where you ask for it](#what-is-shown-and-sent).

- **Length:** up to 119 characters. Others than plain ASCII become `?`.
- **Space:** 4 KB, some 80 short messages. When it is full, the oldest go, and the web app shows how many.
- **A restart** loses the messages that were not sent yet.

!!! warning "Do not log passwords, tokens or personal data"

    Everybody with an account on your server can read the logs.

### A name for each tab

With one line, a tab gets a name of its own. You then see where each message comes from. The example measures something in a tab of its own:

<div class="steps" markdown>

1. Open your sketch, and press the three dots at the top right.

    ![The three dots at the top right are marked](../assets/logs/three-dots.png){ .shot width="640" }

2. Choose **New Tab**.

    ![The menu, with New Tab marked](../assets/logs/new-tab.png){ .shot width="640" }

3. Type `sensor.h`, and press **OK**.

    ![The window for the name of the new tab, with sensor.h](../assets/logs/name.png){ .shot width="560" }

4. Give the tab its name with `LOG_MODULE_REGISTER`:

    ``` c title="sensor.h"
    #pragma once
    LOG_MODULE_REGISTER(sensor);

    static void sensor_read(void) {
      int value = analogRead(A0);
      LOG_INF("value %d", value);
    }
    ```

    ![The tab sensor.h, with the line LOG_MODULE_REGISTER marked](../assets/logs/module.png){ .shot width="640" }

5. In the first tab, put `#include "sensor.h"` below the other `#include` lines. Call `sensor_read();` where you want to measure.

    ![The first tab, with the line #include "sensor.h" marked](../assets/logs/include.png){ .shot width="640" }

</div>

!!! success "It worked if"

    The Serial Monitor shows `INF: sensor: value 512`, and the web app shows `sensor` under **Module**:

    ![The page Logs of the web app, with the column Module marked](../assets/web/logs-module.png){ .shot width="640" }

The name has up to 32 letters, digits and `_`. A tab without the line is called `sketch`. FUOTA's own messages are `fuota` and `tls`.

### What is shown and sent

For one tab:

| In the tab | Serial Monitor shows | Tracegale gets |
| --- | --- | --- |
| `LOG_MODULE_REGISTER(sensor);` | Everything | Everything but `LOG_DBG` |
| `LOG_MODULE_REGISTER(sensor, LOG_LEVEL_DBG);` | Everything | Everything |
| `LOG_MODULE_REGISTER(sensor, LOG_LEVEL_WRN);` | Warnings and errors | Warnings and errors |

For all tabs that have no level of their own, at the top of the sketch:

| | Tracegale gets |
| --- | --- |
| `TRACEGALE_LOG_LEVEL(LOG_LEVEL_DBG);` | Everything |
| `TRACEGALE_LOG_LEVEL(LOG_LEVEL_NONE);` | Nothing. This one counts for all tabs |

??? question "Can I use `.c` and `.cpp` tabs?"

    Yes. They need `#include <FuotaLog.h>` at the top. For a `.c` tab, also tell the sketch that the function is written in C:

    ``` c title="sensor.c"
    #include <Arduino.h>
    #include <FuotaLog.h>
    LOG_MODULE_REGISTER(sensor);

    void sensor_read(void) {
      LOG_INF("value %d", analogRead(A0));
    }
    ```

    ``` cpp title="In the first tab"
    extern "C" void sensor_read(void);
    ```

??? question "I know this from Zephyr"

    It is written the same way, with or without a level, and the level is a limit for all outputs. Two things are different:

    - The include is `#include <FuotaLog.h>`. `FuotaTracegale.h` already has it.
    - `LOG_MODULE_REGISTER` can be in several headers of one sketch, which Zephyr does not allow. `LOG_MODULE_DECLARE` does the same.

    Inside a function, as Zephyr wants it in headers, it counts for this function only. That works in all tabs but `.c`:

    ``` c
    static inline void foo(void) {
      LOG_MODULE_DECLARE(foo, LOG_LEVEL_DBG);
      LOG_INF("foo");
    }
    ```

## Crashes

There is nothing to do in the sketch. When it crashes, the board restarts after 8 seconds, and the next check-in sends:

1. A log message, such as `restarted after a crash: access to a wrong address 0x00000010, in the code at 0x00000068`.
2. A crash report. With the build's `.elf` file, the web app shows the functions that were running, with file and line.

If a new version crashes and the old one comes back, the old one sends the report of the new one.

To see one, do [exercise 8](../exercises/8-crash.md).

### For every version you release

[Sending the update from the IDE](tracegale.md#from-the-ide) uploads the `.elf` too. By hand:

<div class="steps" markdown>

1. Choose **Sketch > Export Compiled Binary**.

    ![The Sketch menu, with Export Compiled Binary marked](../assets/export/export-compiled-binary.png){ .shot width="600" }

2. In the web app, open **Symbols**, and upload `SKETCH.ino.VERSION.elf` from the sketch's `build/fuota.avr.teensy41` folder.

    ![The web app's page Symbol files, with the field for the file marked](../assets/web/symbols.png){ .shot width="640" }

</div>

!!! warning "Keep the `.elf` file of exactly the build that is on the boards"

    Building the same sketch again on another PC can give a different one. A crash whose file is missing waits in the web app until
    you upload it. Files of earlier exports are in the folder `older`.

??? question "What is not reported?"

    - A sketch that hangs without crashing. During the trial of an update, the old version comes back.
    - A crash before a power cut: it is kept in RAM, which only a restart leaves alone.
    - Of several crashes between two check-ins, only the last is kept.

??? question "What is in a crash report?"

    The CPU's registers and up to 4 KB of the stack. That can include passwords that a function was using. Everybody with an
    account on your server can download it.

??? question "I use `CrashReport`"

    It works as before.
