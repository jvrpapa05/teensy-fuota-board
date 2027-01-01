---
icon: lucide/arrow-left-right
---

# Share the modem

Your sketch and Tracegale can use the same modem, one after the other.

In the example `04_shared_modem`, the sketch's own code is a ping every 30 seconds. Put yours in its place. For readings to a web or MQTT server, start
from [Your own server](own-server.md).

## Set it up

--8<-- "includes/tracegale-needs.md"

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 1_Start_here > 04_shared_modem**.

    ![The File menu, with the example 04_shared_modem marked](../assets/share/example.png){ .shot width="640" }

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

## Who has its turn

You decide when:

``` cpp
FuotaTracegale tracegale(Serial7, TRACEGALE_CONF);

void loop() {
  sendMyMeasurements(); // (1)!

  if (tracegale.due()) tracegale.check_in(); // (2)!
  if (tracegale.update_ready()) FUOTA.restart(); // (3)!
}
```

1.  Your own code, with AT commands or any library. It must be **done** with the modem here.
1.  Uses the modem until it returns: some 10 seconds, or minutes when there is an update.
1.  Or wait for a moment that suits your device.

## What it expects, and what it leaves

**Before:** the modem is on, at the speed your sketch set, with its APN.

**After:** your own settings are as they were. Which of the modem's commands the library uses is on the modem's page:
[SIM7600](../hardware/sim7600.md#what-the-library-uses).

## Shorter interruptions

=== "Limit the time"

    ``` cpp
    tracegale.check_in(60); // a longer download goes on next time
    ```

=== "Do something meanwhile"

    ``` cpp
    void read_sensors() { /* must not use the modem */ }

    TRACEGALE_WHILE_WAITING(read_sensors);
    ```

## A modem that hangs

When a connection hangs inside the modem, or an answer never came, the library restarts the modem with its own command. That
takes some 30 seconds, and your own connections and unsaved settings are lost.

Write your own function if your modem needs settings again after a restart, or if your board can switch its power:

``` cpp
void modem_restart() {
  // restart it, wait until it answers again, and send your settings
}

TRACEGALE_RESTART_MODEM(modem_restart);
```
