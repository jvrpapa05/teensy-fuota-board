---
icon: lucide/chart-line
---

# Metrics

Values that your boards measure, as charts in the web app. A sketch with [Tracegale](tracegale.md) sends them at each check-in.

The example `05_metrics` needs no sensor: it measures the Teensy's temperature, and counts how often you touch pin 2 with a wire from GND.

## Set it up

--8<-- "includes/tracegale-needs.md"

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 1_Start_here > 05_metrics**.

    ![The File menu, with the example 05_metrics marked](../assets/metrics/example.png){ .shot width="640" }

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

## Your own

``` cpp
TRACEGALE_METRIC_GAUGE_DEFINE(battery_mv); // (1)!
TRACEGALE_METRIC_COUNTER_DEFINE(door_opened); // (2)!

void loop() {
  TRACEGALE_METRIC_SET(battery_mv, 3712);
  if (doorOpened()) TRACEGALE_METRIC_ADD(door_opened, 1);
}
```

1.  A **gauge** is a reading. The latest one is sent.
1.  A **counter** adds up. What was added since the last check-in is sent.

- **Names:** up to 32 letters, digits and `_`, each defined once. For use in another file, write
  `TRACEGALE_METRIC_DECLARE(battery_mv);` there.
- **Values:** whole numbers. Use a smaller unit for fractions: 3712 mV, not 3.712 V.
- **Interrupts** may use them too.
- **How often:** one value for each check-in, so `TRACEGALE_INTERVAL_SECONDS` decides how fine the chart is.

Nothing is lost when a check-in fails: the next one sends it. A restart loses what was not sent yet.

!!! tip "Does your sketch save files?"

    Then watch the space they take. It shows a board that measures but cannot send:

    ``` cpp
    TRACEGALE_METRIC_GAUGE_DEFINE(files_used_kb);
    TRACEGALE_METRIC_SET(files_used_kb, myfs.usedSize() / 1024); // myfs: your LittleFS_Program
    ```

## What every board sends by itself

| In the web app | |
| --- | --- |
| Uptime | Since the last restart |
| Free memory, lowest free memory | What is left in **RAM2**, for `malloc()`, `new`, `String` and network buffers. If it goes down day after day, the sketch does not give memory back |
| Least unused stack | What was always left in **RAM1**, for local variables. Near 0, the sketch is about to crash |
| Failed check-ins, check-in time | How well the board reaches the server |

There is nothing to do in the sketch.

## Why it restarted

On the device's page, **Last restart** says why the board last started:

| | |
| --- | --- |
| **Power on** | The power came back. Also after an Upload, or the button on the Teensy |
| **Software** | The sketch did it, such as to install an update. Also after a crash, which then has [a report](logs-and-crashes.md#crashes) |
| **Watchdog** | The sketch was stuck, and the watchdog restarted the board |

## Where to see them

Open a device, then **Metrics**. **Metrics** in the menu shows all your boards together, and compares firmware versions.
