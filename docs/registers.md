# Registers

All registers are eight bits. Values of more than one byte are stored MSB first (big endian), as on the CAN4VSCP Beijing. Registers marked *rw* are saved in flash one second after the last write; the status registers are not saved. Read the registers of a page by first selecting the page with the page select standard registers (0x92 MSB, 0x93 LSB). Over Wi-Fi the registers can also be read and written with Level II register events at address *page × 256 + register* (see [Transports](./transports.md)).

How the inputs and outputs work is described in [Inputs and outputs](./io.md).

## Page 0

### Zone information

| Register | Page | Access | Default | Description |
| -------- | ---- | ------ | ------- | ----------- |
| 0 | 0 | rw | 0 | Zone the module belongs to |
| 1 | 0 | rw | 0 | Subzone the module belongs to |
| 2 | 0 | rw | 0 | Subzone for channel 0 |
| 3 | 0 | rw | 1 | Subzone for channel 1 |
| 4 | 0 | rw | 2 | Subzone for channel 2 |
| 5 | 0 | rw | 3 | Subzone for channel 3 |
| 6 | 0 | rw | 4 | Subzone for channel 4 |
| 7 | 0 | rw | 5 | Subzone for channel 5 |
| 8 | 0 | rw | 6 | Subzone for channel 6 |
| 9 | 0 | rw | 7 | Subzone for channel 7 |
| 10 | 0 | rw | 8 | Subzone for channel 8 |
| 11 | 0 | rw | 9 | Subzone for channel 9 |

### I/O direction

A bit set to 1 makes the channel an input, 0 an output.

| Register | Page | Access | Default | Description |
| -------- | ---- | ------ | ------- | ----------- |
| 12 | 0 | rw | 0 | I/O direction MSB<br><br>**Bit 0** - Direction channel 8.<br>**Bit 1** - Direction channel 9.<br>**Bit 2-7** - Reserved (read as 0). |
| 13 | 0 | rw | 0 | I/O direction LSB<br><br>**Bit 0** - Direction channel 0.<br>**Bit 1** - Direction channel 1.<br>**Bit 2** - Direction channel 2.<br>**Bit 3** - Direction channel 3.<br>**Bit 4** - Direction channel 4.<br>**Bit 5** - Direction channel 5.<br>**Bit 6** - Direction channel 6.<br>**Bit 7** - Direction channel 7. |

### Status

The state of each channel. Not saved: outputs are off after a start.

| Register | Page | Access | Default | Description |
| -------- | ---- | ------ | ------- | ----------- |
| 14 | 0 | rw | 0 | Status channel 0<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |
| 15 | 0 | rw | 0 | Status channel 1<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |
| 16 | 0 | rw | 0 | Status channel 2<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |
| 17 | 0 | rw | 0 | Status channel 3<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |
| 18 | 0 | rw | 0 | Status channel 4<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |
| 19 | 0 | rw | 0 | Status channel 5<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |
| 20 | 0 | rw | 0 | Status channel 6<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |
| 21 | 0 | rw | 0 | Status channel 7<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |
| 22 | 0 | rw | 0 | Status channel 8<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |
| 23 | 0 | rw | 0 | Status channel 9<br><br>**Read** - 1 if the channel is on (an output that is on, an input that is high), else 0.<br>**Write** - 1 turns the output on, 0 turns it off. A write stops a pulse train on the output and restarts its protection timer. A write to an input, to a disabled output or of another value than 0 or 1 is refused. |

### Output control

| Register | Page | Access | Default | Description |
| -------- | ---- | ------ | ------- | ----------- |
| 24 | 0 | rw | 0x98 | Output control channel 0<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |
| 25 | 0 | rw | 0x98 | Output control channel 1<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |
| 26 | 0 | rw | 0x98 | Output control channel 2<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |
| 27 | 0 | rw | 0x98 | Output control channel 3<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |
| 28 | 0 | rw | 0x98 | Output control channel 4<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |
| 29 | 0 | rw | 0x98 | Output control channel 5<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |
| 30 | 0 | rw | 0x98 | Output control channel 6<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |
| 31 | 0 | rw | 0x98 | Output control channel 7<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |
| 32 | 0 | rw | 0x98 | Output control channel 8<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |
| 33 | 0 | rw | 0x98 | Output control channel 9<br><br>**Bit 0** - Enable pulse (pulse train with the pulse time in page 1).<br>**Bit 1** - Send an alarm when the protection timer turns the output off.<br>**Bit 2** - Enable the protection timer.<br>**Bit 3** - Send On when the output goes on.<br>**Bit 4** - Send Off when the output goes off.<br>**Bit 5-6** - Reserved.<br>**Bit 7** - Enable the output. |

### Input control

| Register | Page | Access | Default | Description |
| -------- | ---- | ------ | ------- | ----------- |
| 34 | 0 | rw | 0x83 | Input control channel 0<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |
| 35 | 0 | rw | 0x83 | Input control channel 1<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |
| 36 | 0 | rw | 0x83 | Input control channel 2<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |
| 37 | 0 | rw | 0x83 | Input control channel 3<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |
| 38 | 0 | rw | 0x83 | Input control channel 4<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |
| 39 | 0 | rw | 0x83 | Input control channel 5<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |
| 40 | 0 | rw | 0x83 | Input control channel 6<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |
| 41 | 0 | rw | 0x83 | Input control channel 7<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |
| 42 | 0 | rw | 0x83 | Input control channel 8<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |
| 43 | 0 | rw | 0x83 | Input control channel 9<br><br>**Bit 0** - Send On/TurnOn when the input goes on.<br>**Bit 1** - Send Off/TurnOff when the input goes off.<br>**Bit 2** - 0 = send On/Off, 1 = send TurnOn/TurnOff. In button input mode 0 = TurnOn, 1 = TurnOff.<br>**Bit 3** - Alarm when the input goes low.<br>**Bit 4** - Alarm when the input goes high.<br>**Bit 5** - Continuous alarm: repeat the alarm every second while the condition is there.<br>**Bit 6** - Button input mode.<br>**Bit 7** - Enable the input. |

### Module setup

| Register | Page | Access | Default | Description |
| -------- | ---- | ------ | ------- | ----------- |
| 44 | 0 | rw | 0 | Module control<br><br>**Bit 0** - No repeated events from a held button input.<br>**Bit 1-6** - Reserved.<br>**Bit 7** - Enable the internal pull-ups on the inputs. |
| 45 | 0 | rw | 0 | I/O value interval. Seconds between CLASS1.DATA, I/O value (15, 1) events with the state of all channels. 0 = off. See [Events](./events.md). |
| 46 | 0 | rw | 3 | Debounce count. An input change counts when it has been there for this many 10 ms samples (0 is the same as 1).<br>Button inputs: the button must be held for (this value + 1) × 100 ms before TurnOn/TurnOff is sent, and the event repeats at that interval. |
| 47 | 0 | rw | 2 | Short pulse length in ms for the SHORTPULSE action. 0 = as short as possible. |
| 48 | 0 | rw | 0 | **ESP32** Transport, used after the next restart.<br>**0** - CAN (CAN4VSCP, VSCP Level I).<br>**1** - Wi-Fi (VSCP Level II).<br>The default is set in menuconfig. Can also be changed by holding the init button for ten seconds. See [Transports](./transports.md). |

## Page 1

### Pulse time

16-bit seconds (1 to 65535, about 18 hours), MSB first. The time the output is on and the time it is off in a pulse train. 0 = no pulsing.

| Register | Page | Access | Default | Description |
| -------- | ---- | ------ | ------- | ----------- |
| 0 | 1 | rw | 0 | Pulse time channel 0 (MSB) |
| 1 | 1 | rw | 0 | Pulse time channel 0 (LSB) |
| 2 | 1 | rw | 0 | Pulse time channel 1 (MSB) |
| 3 | 1 | rw | 0 | Pulse time channel 1 (LSB) |
| 4 | 1 | rw | 0 | Pulse time channel 2 (MSB) |
| 5 | 1 | rw | 0 | Pulse time channel 2 (LSB) |
| 6 | 1 | rw | 0 | Pulse time channel 3 (MSB) |
| 7 | 1 | rw | 0 | Pulse time channel 3 (LSB) |
| 8 | 1 | rw | 0 | Pulse time channel 4 (MSB) |
| 9 | 1 | rw | 0 | Pulse time channel 4 (LSB) |
| 10 | 1 | rw | 0 | Pulse time channel 5 (MSB) |
| 11 | 1 | rw | 0 | Pulse time channel 5 (LSB) |
| 12 | 1 | rw | 0 | Pulse time channel 6 (MSB) |
| 13 | 1 | rw | 0 | Pulse time channel 6 (LSB) |
| 14 | 1 | rw | 0 | Pulse time channel 7 (MSB) |
| 15 | 1 | rw | 0 | Pulse time channel 7 (LSB) |
| 16 | 1 | rw | 0 | Pulse time channel 8 (MSB) |
| 17 | 1 | rw | 0 | Pulse time channel 8 (LSB) |
| 18 | 1 | rw | 0 | Pulse time channel 9 (MSB) |
| 19 | 1 | rw | 0 | Pulse time channel 9 (LSB) |

### Protection time

16-bit seconds (1 to 65535, about 18 hours), MSB first. An output that is on is turned off when it has not been set on again within this time. Used when bit 2 of the output control register is set. Writing a new time restarts the timer of an output that is on.

| Register | Page | Access | Default | Description |
| -------- | ---- | ------ | ------- | ----------- |
| 20 | 1 | rw | 0 | Protection time channel 0 (MSB) |
| 21 | 1 | rw | 0 | Protection time channel 0 (LSB) |
| 22 | 1 | rw | 0 | Protection time channel 1 (MSB) |
| 23 | 1 | rw | 0 | Protection time channel 1 (LSB) |
| 24 | 1 | rw | 0 | Protection time channel 2 (MSB) |
| 25 | 1 | rw | 0 | Protection time channel 2 (LSB) |
| 26 | 1 | rw | 0 | Protection time channel 3 (MSB) |
| 27 | 1 | rw | 0 | Protection time channel 3 (LSB) |
| 28 | 1 | rw | 0 | Protection time channel 4 (MSB) |
| 29 | 1 | rw | 0 | Protection time channel 4 (LSB) |
| 30 | 1 | rw | 0 | Protection time channel 5 (MSB) |
| 31 | 1 | rw | 0 | Protection time channel 5 (LSB) |
| 32 | 1 | rw | 0 | Protection time channel 6 (MSB) |
| 33 | 1 | rw | 0 | Protection time channel 6 (LSB) |
| 34 | 1 | rw | 0 | Protection time channel 7 (MSB) |
| 35 | 1 | rw | 0 | Protection time channel 7 (LSB) |
| 36 | 1 | rw | 0 | Protection time channel 8 (MSB) |
| 37 | 1 | rw | 0 | Protection time channel 8 (LSB) |
| 38 | 1 | rw | 0 | Protection time channel 9 (MSB) |
| 39 | 1 | rw | 0 | Protection time channel 9 (LSB) |

## Page 2

| Register | Page | Access | Description |
| -------- | ---- | ------ | ----------- |
| 0-63 | 2 | rw | Decision matrix, eight rows of eight bytes. See [Decision matrix](./decisionmatrix.md) |

## Standard registers

The standard registers 0x80-0xFF are as in the [VSCP specification](https://grodansparadis.github.io/vscp-doc-spec/#/./vscp_register_abstraction_model). Some values for this module:

| Register | Value |
| -------- | ----- |
| 0x80 Alarm status | See [Alarms](./alarms.md). Cleared when read |
| 0x94-0x96 Firmware version | 1.2.0 |
| 0x97 Bootloader algorithm | 0xFF, no VSCP bootloader |
| 0xD0-0xDF GUID | `FF:FF:FF:FF:FF:FF:FF:FE:<Wi-Fi MAC>:00:00` |
| 0xE0-0xFF MDF URL | `eurosource.se/beijing_esp32.xml` (menuconfig) |

[filename](./bottom-copyright.md ':include')
