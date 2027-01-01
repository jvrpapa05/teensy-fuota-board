Copied unchanged; make changes there, not here:

- `wire`, `der`, `identity`, `sha256`: https://github.com/jvrpapa05/tracegale-firmware,
  1.0.0-rc.34 (c98471f). Apache-2.0, in LICENSE. `identity.h` is `include/tracegale/identity.h` there.
- `s76_mqtt`, except that it speaks HTTPS too since 0.27.0 (all with `http` in its name, and `../fuota_http.h`): MQTT over the SIM7600's TLS, from teensy_zephyr_migrate (8fc79b8),
  `apps/dfu_migrate/src/board/`. Copyright PHITES.
  Under the license of the whole package, not Apache-2.0.
