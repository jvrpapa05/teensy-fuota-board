# Teensy 4.1 (FUOTA) for Arduino IDE

A board for Arduino IDE whose **Upload** puts [MCUboot](https://github.com/mcu-tools/mcuboot)
and your signed sketch on a Teensy 4.1 together. After that the sketch can be updated without
Upload, over USB or 4G, and a new version that does not work is rolled back.

## Documentation

From version 0.3.0 it is in the zip: open `docs/index.html`.

Installation, exercises, guides and reference are in [website/](website/docs/index.md), made
for reading in a browser. With Python 3 on Linux:

```sh
cd website
python3 -m venv venv && venv/bin/pip install -r requirements.txt
venv/bin/zensical serve
```

Then open http://127.0.0.1:8000.

See [NOTICE](NOTICE) for what this is made from.
