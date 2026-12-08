# Differences from the CAN4VSCP Beijing

The ESP32 module has the same register map (pages 0-2), events, alarms and decision matrix as the [CAN4VSCP Beijing](https://github.com/grodansparadis/can4vscp-beijing) (firmware 1.1.6, MDF version 9). On a CAN4VSCP bus it works as the CAN4VSCP Beijing. These are the differences.

## New

| | |
| - | - |
| Wi-Fi | VSCP Level II over the link protocol, UDP, multicast and MQTT, as an alternative to CAN. See [Transports](./transports.md). |
| Page 0, register 48 | Transport (0 = CAN, 1 = Wi-Fi). |
| Init button held 10 s | Changes the transport and restarts. |
| Fast inputs | Inputs are sampled every 10 ms and debounced with the debounce count (page 0, register 46), so a change is reported within a few tens of ms. The CAN4VSCP Beijing compared the inputs once a second. |
| Polarity | Outputs and inputs can be set to be active low in menuconfig, for boards with inverting drivers. |
| MDF | `beijing_esp32.xml` in the [mdf](https://github.com/grodansparadis/vscp-din-wireless-esp32-beijing/tree/main/mdf) folder, with the new register and the events as they are sent. |

## Fixed

These are things the CAN4VSCP Beijing firmware 1.1.6, its manual or its MDF did not do as documented. The ESP32 firmware does it the documented way.

| CAN4VSCP Beijing 1.1.6 | ESP32 |
| ---------------------- | ----- |
| Input changes were checked once a second, so a change shorter than a second could be missed. | Inputs are sampled every 10 ms. |
| The pulse time was read with the wrong register offsets (the MSB used twice, channel *n* reading the registers of another channel, PULSEON always loading the timer of channel 0). | Each channel uses its own 16-bit pulse time. |
| The protection timer was loaded from the pulse time registers at start, and it also ran while the output was off and started over by itself. | The timer runs while the output is on, and starts over each time the output is set on. |
| A write to a status register sent On/Off depending on the wrong register. | On/Off depend on bits 3 and 4 of the output control register, as for the other ways to set an output. |
| The STATUS action always sent Off, and nothing for an input or a disabled output. | STATUS sends On or Off with the real state, for inputs and outputs. |
| STATUSALL skipped channel 9. | All ten channels. |
| The I/O value event was sent every second whatever interval was set in register 45. | Every *n* seconds. |
| Button inputs also sent On/Off events once a second when bits 0/1 were set. | Button inputs send only TurnOn/TurnOff, as documented. |
| SHORTPULSE was done only when byte 0 of the event was the subzone of the channel (not documented). | SHORTPULSE is done when the decision matrix row matches. Use the zone/subzone flags of the row to filter. |
| The pull-up bit (register 44, bit 7) only gave pull-ups on channel 0 and 1. | Pull-ups on all inputs. |
| The manual said the button debounce count was in 10 ms steps, but each channel was checked every 100 ms. | Same timing, now documented: (count + 1) × 100 ms. |
| The manual said the I/O value event had two bytes, outputs and inputs; the MDF said the same. | Three bytes as it was always sent: data coding, channel 8-9, channel 0-7. |
| The alarm was documented as CLASS1.ALARM, Type 1. | CLASS1.ALARM, Alarm occurred (1, 2), as the firmware always sent it. |
| The MDF said the short pulse was in 10 ms steps, with default 0. | Milliseconds, default 2 (as the firmware). |
| In the MDF all bits of register 13 had position 0, and the setup recipe used an abstraction that does not exist. | Fixed in `beijing_esp32.xml`. |

## Not the same

- **On/Off only on a change.** Setting an output sends On or Off only when its state changes. The CAN4VSCP Beijing sent one for every write to a status register.
- **Status registers refuse writes to inputs** and to disabled outputs. The CAN4VSCP Beijing accepted them and did nothing.
- **Alarm events have priority 0** (highest), the other events priority 3.
- **No VSCP bootloader.** The firmware is updated over USB or serial (`idf.py flash`). The bootloader algorithm register reads 0xFF.
- **GUID** is made from the Wi-Fi MAC address instead of being programmed.
- **I/O is 3.3 V** logic on the ESP32 (5 V on the CAN4VSCP Beijing).

[filename](./bottom-copyright.md ':include')
