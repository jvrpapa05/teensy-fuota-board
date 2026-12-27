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

Each shows on the Serial Monitor right away, and in the web app after the next check-in. `LOG_DBG` is only sent with
`tracegale.log_level = LOG_LEVEL_DBG;` in `setup()`.

- **Length:** up to 119 characters. Others than plain ASCII become `?`.
- **Space:** 4 KB, some 80 short messages. When it is full, the oldest go, and the web app shows how many.
- **A restart** loses the messages that were not sent yet.

!!! warning "Do not log passwords, tokens or personal data"

    Everybody with an account on your server can read the logs.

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
