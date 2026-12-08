# Beijing I/O module firmware (ESP32)

ESP-IDF 6.0+ project for the VSCP Beijing I/O module on the ESP32-S3 (and the ESP32, ESP32-C3 and other ESP32 chips with a TWAI controller).

| File | |
| ---- | - |
| `main/main.c` | Start: settings, transport (CAN or Wi-Fi), GUID |
| `main/beijing.c`, `beijing.h` | The node: ten I/O channels (inputs with debounce, button mode and alarms; outputs with pulse trains, short pulses and protection timers), registers, decision matrix. Runs the vscp-firmware Level II code as a Level I node on CAN and a Level II node on Wi-Fi |
| `main/can_transport.c` | CAN4VSCP over the TWAI controller (125 kbit/s, 29-bit ids) |
| `main/link_server.c`, `udp_transport.c`, `mqtt_transport.c` | Wi-Fi transports: VSCP link protocol, UDP/multicast and MQTT |
| `main/Kconfig.projbuild` | Settings (`idf.py menuconfig` → VSCP Beijing I/O module), with GPIO defaults for each target |
| `sdkconfig.defaults.esp32c3` | ESP32-C3 only: log on USB, as UART0 is used for channel 8 and 9 |

```bash
cp sdkconfig.defaults.local.example sdkconfig.defaults.local   # Wi-Fi settings, not committed
idf.py set-target esp32s3
idf.py build flash monitor
```

See the [user manual](../docs/firmware.md) for the settings and the [register map](../docs/registers.md).
