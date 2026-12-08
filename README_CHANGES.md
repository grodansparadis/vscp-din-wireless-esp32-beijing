# Changes in vscp-din-wireless-esp32-beijing

Every change that goes into a release is listed here, newest release first.
Add each change under **Unreleased** when it is made. When a release is
tagged, rename **Unreleased** to the version and date, and start a new
**Unreleased** section above it.

## Unreleased

- Added a GitHub Actions build (firmware and host test) and its badge in the README.
- ESP32 firmware for the Beijing I/O module, with selectable CAN (CAN4VSCP,
  Level I) or Wi-Fi (Level II: link protocol, UDP, multicast, MQTT) transport.
  Same register map, events and decision matrix as the CAN4VSCP Beijing 1.1.6;
  new transport register (page 0, 48). Targets the ESP32-S3, with GPIO
  defaults also for the ESP32 and ESP32-C3.
- Fixes from the PIC firmware: inputs sampled every 10 ms instead of once a
  second, pulse and protection timer registers, STATUS/STATUSALL actions, I/O
  value interval, button inputs, pull-ups on all inputs.
- MDF `mdf/beijing_esp32.xml` and a docsify user manual in `docs`.
- Copied Accra schema/pcb as starting point (1d2f225)
- Initial commit (00fe727)

No release has been tagged yet.
