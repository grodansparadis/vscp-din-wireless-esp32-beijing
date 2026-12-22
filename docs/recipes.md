# Recipes

Register values are in decimal unless they start with 0x. All registers are in page 0 unless the page is given.

## Door contact with an alarm

A reed contact on channel 8 between the input and GND. The door is closed when the contact is closed (input low). Send On/Off when the door opens and closes, and an alarm when it opens.

| Page | Register | Value | |
| ---- | -------- | ----- | - |
| 0 | 44 | 0x80 | Internal pull-ups on |
| 0 | 12 | 0x01 | Channel 8 is an input |
| 0 | 42 | 0x93 | Enabled, alarm on high, On and Off events |
| 0 | 46 | 5 | 50 ms debounce for the reed contact |

Opening the door sends CLASS1.INFORMATION, On (20, 3) and CLASS1.ALARM, Alarm occurred (1, 2) with index 8, and sets bit 1 in the alarm register. Closing it sends Off (20, 4). Set register 42 to 0xB3 to repeat the alarm every second while the door is open.

## Wall button that toggles a lamp

A push button on channel 0 of one Beijing module (A) toggles a relay on channel 5 of another (B). Both in zone 1, subzone 2.

Module **A**:

| Page | Register | Value | |
| ---- | -------- | ----- | - |
| 0 | 0 | 1 | Zone 1 |
| 0 | 2 | 2 | Subzone of channel 0 |
| 0 | 44 | 0x81 | Pull-ups on, no repeated events while the button is held |
| 0 | 13 | 0x01 | Channel 0 is an input |
| 0 | 34 | 0xC0 | Enabled, button input mode, sends TurnOn |

Module **B**, decision matrix row 0 (page 2, registers 0-7):

| Register | Value | |
| -------- | ----- | - |
| 0 | 0x00 | Originating address (not checked) |
| 1 | 0x98 | Enabled, check zone and subzone |
| 2 | 0xFF | Class mask |
| 3 | 0x1E | Class filter: 30, CLASS1.CONTROL |
| 4 | 0xFF | Type mask |
| 5 | 0x05 | Type filter: 5, TurnOn |
| 6 | 0x05 | TOGGLE |
| 7 | 0x05 | Channel 5 |

and zone 1 (register 0), subzone 2 (register 1) on module B. Each press sends one TurnOn from A, and B toggles the relay and sends On or Off.

## Output that turns itself off

A heater on channel 3 that must never stay on if the controller stops talking. The controller sends SET (or writes 1 to register 17) at least every 5 minutes while the heater should be on.

| Page | Register | Value | |
| ---- | -------- | ----- | - |
| 1 | 26 | 0x01 | Protection time channel 3 (MSB) |
| 1 | 27 | 0x2C | Protection time channel 3 (LSB): 300 s |
| 0 | 27 | 0x9E | Enabled, On/Off events, protection timer, alarm when it trips |

If five minutes pass without a new SET the heater is turned off, bit 0 is set in the alarm register and CLASS1.ALARM, Alarm occurred (1, 2) is sent with index 3.

## Blinking output

Channel 6 on for 2 s, off for 2 s:

| Page | Register | Value | |
| ---- | -------- | ----- | - |
| 1 | 12 | 0 | Pulse time channel 6 (MSB) |
| 1 | 13 | 2 | Pulse time channel 6 (LSB): 2 s |
| 0 | 30 | 0x81 | Enabled, pulse. No On/Off events |

Write 0x80 to register 30 to stop it. The PULSEON and PULSEOFF decision matrix actions start and stop it from events.

## Report all channels every minute

| Page | Register | Value | |
| ---- | -------- | ----- | - |
| 0 | 45 | 60 | CLASS1.DATA, I/O value every 60 s |

[filename](./bottom-copyright.md ':include')
