# vscp-din-wireless-esp32-beijing

[![Build](https://github.com/grodansparadis/vscp-din-wireless-esp32-beijing/actions/workflows/build.yml/badge.svg)](https://github.com/grodansparadis/vscp-din-wireless-esp32-beijing/actions/workflows/build.yml)

Version 2 of the Beijing I/O module: the [CAN4VSCP Beijing](https://github.com/grodansparadis/can4vscp-beijing) on an ESP32-S3, with CAN **or** Wi-Fi.

Beijing has ten I/O channels, each an input or an output. Inputs send On/Off or TurnOn/TurnOff events when they change, raise alarms, and can work as button inputs. Outputs are set by registers and by other nodes' events through the decision matrix, and can pulse, give short pulses and turn themselves off with a protection timer. It has the same registers, events and decision matrix as the CAN4VSCP Beijing.

The transport is selectable (register, init button or menuconfig):

- **CAN** - a VSCP Level I node on a CAN4VSCP bus (125 kbit/s, nickname discovery)
- **Wi-Fi** - a VSCP Level II node: VSCP link protocol (TCP/IP), UDP, multicast and MQTT

## Documentation

* [User manual](https://grodansparadis.github.io/vscp-din-wireless-esp32-beijing/) (the `docs` folder, made with [docsify](https://docsify.js.org))

## Project files

| Folder | |
| ------ | - |
| `firmware` | ESP-IDF (6.0 or later) firmware. See [Building and flashing](docs/firmware.md) |
| `mdf` | Module Description File, `beijing_esp32.xml` |
| `kicad` | Schematics and PCB (KiCad). Still the Accra ESP32-C3 board they were started from; the ESP32-S3 board is to come |
| `docs` | User manual (docsify) |

## Quick start

```bash
cd firmware
cp sdkconfig.defaults.local.example sdkconfig.defaults.local   # Wi-Fi: set SSID and password
idf.py set-target esp32s3
idf.py build flash monitor
```

To view the manual locally: `npx docsify-cli serve docs`.

Part of the [VSCP Project](https://www.vscp.org).

Copyright 2015-2026 (C) Åke Hedman, [Grodans Paradis AB](https://www.grodansparadis.com).
Licensed under the MIT License. See the LICENSE file.
