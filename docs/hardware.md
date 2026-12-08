# Hardware

## Most current information

You find the most current information about the module in its repository <https://github.com/grodansparadis/vscp-din-wireless-esp32-beijing>. Schematics and PCB are made in [KiCad](https://kicad.org) and are in the `kicad` folder.

> The Beijing board for the ESP32-S3 is being designed. The KiCad files in the repository are still the Accra ESP32-C3 board they were started from. Until the board is ready the firmware runs on an ESP32-S3 (or ESP32) DevKit with a 3.3 V CAN transceiver such as the SN65HVD230/232.

## The board

The board is planned to have

- an ESP32-S3-WROOM-1 module (native USB for flashing and the log)
- a 3.3 V CAN transceiver with a bus protector and a 120 Ω terminator on a jumper
- a switching regulator for +9 to +28 V in, so the module can be powered over the CAN4VSCP bus
- ten I/O channels on a terminal block
- a status LED, a power LED and an init button

## GPIO use

These are the defaults in the firmware (`idf.py menuconfig` → *VSCP Beijing I/O module* → *Board*). Every pin can be changed there.

| Use | ESP32-S3 (default) | ESP32 | ESP32-C3 |
| --- | ------------------ | ----- | -------- |
| Channel 0 | GPIO4 | GPIO25 | GPIO0 |
| Channel 1 | GPIO5 | GPIO26 | GPIO1 |
| Channel 2 | GPIO6 | GPIO27 | GPIO2 |
| Channel 3 | GPIO7 | GPIO32 | GPIO3 |
| Channel 4 | GPIO15 | GPIO33 | GPIO4 |
| Channel 5 | GPIO16 | GPIO4 | GPIO5 |
| Channel 6 | GPIO17 | GPIO13 | GPIO6 |
| Channel 7 | GPIO18 | GPIO14 | GPIO7 |
| Channel 8 | GPIO8 | GPIO18 | GPIO20 (UART0 RX) |
| Channel 9 | GPIO9 | GPIO19 | GPIO21 (UART0 TX) |
| Status LED (lit when high) | GPIO2 | GPIO2 | none |
| Init button (low when pressed) | GPIO0 | GPIO0 | GPIO8 |
| CAN TX (transceiver D) | GPIO10 | GPIO21 | GPIO9 |
| CAN RX (transceiver R) | GPIO11 | GPIO22 | GPIO10 |
| USB D-/D+ (flashing, log) | GPIO19/20 | | GPIO18/19 |

### ESP32-S3

The pin choice keeps away from the strapping pins that matter (GPIO3, 45, 46), the USB pins (19, 20), UART0 (43, 44) and the pins the flash and PSRAM use (26-37). GPIO0 is the boot strapping pin: holding the init button while the module is reset starts the ROM download mode, as the BOOT button on the DevKits.

### ESP32

Only pins that can be both input and output are used for channels (GPIO34-39 are input only). GPIO0 and GPIO2 are strapping pins; the init button on GPIO0 is the BOOT button on most DevKits.

### ESP32-C3

The ESP32-C3-WROOM-02 has 15 GPIOs, and two of them are needed for USB. That leaves 13 for 14 functions, so the C3 build has **no status LED**, and channels 8 and 9 are on the UART0 pins.

- The log is on the USB serial/JTAG port only.
- The ROM bootloader writes to UART0 TX (GPIO21, channel 9) for a moment at reset, before the firmware has set the pins up. Do not use channel 9 for an output that must not change at reset.
- GPIO2, GPIO8 and GPIO9 are strapping pins. GPIO9 (CAN TX) must be high at reset for a normal start; the transceiver D input does not pull it down. Holding the init button (GPIO8) at reset does not change how the module starts.

## I/O channels

The channels are **3.3 V logic**, straight on the ESP32 pins.

- **Outputs** are push-pull and high when on (menuconfig *Outputs are high when on*). Use a driver (transistor, MOSFET, ULN2803, relay board ...) for anything that needs more than a few mA or another voltage.
- **Inputs** are on when high (menuconfig *Inputs are on when high*). A switch, a reed contact or an open collector output is connected between the input and GND with a pull-up; the internal pull-ups (about 45 kΩ) are turned on with bit 7 of the module control register (page 0, register 44). A signal from another circuit must not go above 3.3 V.
- **Button inputs** are pressed when low, so a button between the input and GND with the pull-up on works as on the CAN4VSCP Beijing.

All channels are outputs, and off, after the first start. Set the directions in page 0 registers 12 and 13. See [Inputs and outputs](./io.md).

## Connectors

### CAN and power

| Pin | Use |
| --- | --- |
| 1 | GND |
| 2 | CANL |
| 3 | CANH |
| 4 | +9 to +28 V DC |

See [Connecting to a CAN4VSCP bus](./connecting.md) for the bus cabling.

### USB

The ESP32-S3 and ESP32-C3 have a USB serial/JTAG port on the module. It is used to flash the firmware and to see the log.

### Terminator

Put a jumper on the terminator header to connect the 120 Ω terminator between CANH and CANL, when the module is at one end of the bus.

[filename](./bottom-copyright.md ':include')
