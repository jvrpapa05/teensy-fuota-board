---
icon: lucide/arrow-left-right
---

# Share the modem

Your sketch and Tracegale can use the same SIM7600, one after the other.

**Start from Examples > 01.FUOTA > 1_Start_here > 04_shared_modem.** Its own code is a ping every 30 seconds: put yours in
its place. Set it up like [03_tracegale_sim7600](tracegale.md).

You decide when each has its turn:

``` cpp
FuotaTracegale tracegale(Serial7, TRACEGALE_CONF);

void loop() {
  sendMyMeasurements(); // (1)!

  if (tracegale.due()) tracegale.checkIn(); // (2)!
  if (tracegale.updateReady()) FUOTA.restart(); // (3)!
}
```

1.  Your own code, with AT commands or any library. It must be **done** with the modem here.
2.  Uses the modem until it returns: some 10 seconds, or minutes when there is an update.
3.  Or wait for a moment that suits your device.

## What it expects, and what it leaves

| | |
| --- | --- |
| **Before** | The modem is on, at the speed your sketch set, with its APN |
| **Unchanged after** | Echo, `AT+HTTP...`, `AT+CMQTT...`, TLS context 0 |
| **Changed** | TLS context 1, the `AT+CCH...` service, and three files named `tg_*.der` |

## Shorter interruptions

=== "Limit the time"

    ``` cpp
    tracegale.checkIn(60); // a longer download goes on next time
    ```

=== "Do something meanwhile"

    ``` cpp
    void readSensors() { /* must not use the modem */ }

    void setup() {
      tracegale.whileWaiting = readSensors;
    }
    ```

## A modem that hangs

A connection can hang inside the modem for some 5 minutes. If your board can restart the modem, let it:

``` cpp
void restartModem() {
  // switch its power, or use its reset pin, and wait until it answers again
}

void setup() {
  tracegale.restartModem = restartModem;
}
```
