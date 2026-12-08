# Inputs and outputs

Each of the ten channels is an input or an output, set by a bit in the I/O direction registers (page 0, register 12 for channel 8-9 and register 13 for channel 0-7; 1 = input, 0 = output). All channels are outputs after the first start. A channel that changes direction starts over: an output starts off, an input starts in the state it has, without an event.

The status registers (page 0, 14-23) give the state of each channel: 1 = on, 0 = off. For an output this is the state it is set to, for an input the debounced input.

## Inputs

An input is used only when bit 7 (enable) of its input control register (page 0, 34-43) is set.

### Change events

Inputs are sampled every 10 ms. A change counts when the input has had the new state for *debounce count* samples (page 0, register 46, default 3 = 30 ms). Then, depending on the input control register:

| Bit | When set |
| --- | -------- |
| 0 | The input went on: send CLASS1.INFORMATION, On (20, 3), or CLASS1.CONTROL, TurnOn (30, 5) if bit 2 is set |
| 1 | The input went off: send CLASS1.INFORMATION, Off (20, 4), or CLASS1.CONTROL, TurnOff (30, 6) if bit 2 is set |
| 3 | The input went low: send CLASS1.ALARM, Alarm occurred (1, 2) and set bit 2 in the alarm register |
| 4 | The input went high: send CLASS1.ALARM, Alarm occurred (1, 2) and set bit 1 in the alarm register |
| 5 | Continuous alarm: also send the alarm every second while the input stays in the alarm state |

### Button input mode

With bit 6 set the input is a button input. A button is connected between the input and GND, with a pull-up (module control register bit 7). While the button is held low:

- After (*debounce count* + 1) × 100 ms the module sends CLASS1.CONTROL, TurnOn (30, 5), or TurnOff (30, 6) if bit 2 is set.
- The event is repeated at the same interval as long as the button is held, unless repeats are turned off with bit 0 of the module control register (page 0, register 44). Then only one event is sent for each press.

With the default debounce count of 3 the first event comes after 400 ms and then every 400 ms. A button input does not send On/Off events; the alarm bits still work.

## Outputs

An output is used only when bit 7 (enable) of its output control register (page 0, 24-33) is set. Clearing bit 7 turns the output off and stops a pulse train on it. An enabled output can be set on and off by:

- writing 1 or 0 to its status register (page 0, 14-23)
- the [decision matrix](./decisionmatrix.md) actions SET, CLR, TOGGLE, PULSEON, PULSEOFF and SHORTPULSE

When the output changes it sends CLASS1.INFORMATION, On (20, 3) if bit 3 of the output control register is set, or Off (20, 4) if bit 4 is set. Setting an output to the state it already has sends no event.

### Pulse train

An output can turn on and off by itself, with the pulse time (page 1, registers 0-19, 16-bit seconds, 1 s to 65535 s) as the on time and the off time.

- Start it with bit 0 (enable pulse) of the output control register or with the PULSEON action. The output starts off and changes state every pulse time.
- Stop it by clearing bit 0, with the PULSEOFF action, or by writing 0 or 1 to the status register. PULSEOFF and clearing the bit leave the output off.
- An output with bit 0 set starts pulsing when the module starts.
- With a pulse time of zero the output stays off until a pulse time is written.

### Short pulse

The SHORTPULSE action turns the output on for the time in page 0, register 47 (milliseconds, default 2 ms, at most 255 ms), then off. With 0 the output is turned on and straight off again, well under a millisecond. On is sent when the output goes on (if it was off) and Off when the pulse ends, as set in the output control register.

### Protection timer

The protection timer turns an output off if nobody has set it on again within the protection time (page 1, registers 20-39, 16-bit seconds). It is a safety feature: an output stays on only as long as the controlling node keeps telling it to.

- Enabled with bit 2 of the output control register.
- The timer starts when the output is set on, and starts over each time it is set on again (status register write, SET action, a pulse train turning it on).
- When the time is up the output is turned off, a pulse train on it is stopped, bit 0 is set in the alarm register, and, if bit 1 of the output control register is set, CLASS1.ALARM, Alarm occurred (1, 2) is sent.

## I/O value event

When page 0, register 45 is not zero, CLASS1.DATA, I/O value (15, 1) with the state of all channels is sent every that many seconds. See [Events](./events.md).

[filename](./bottom-copyright.md ':include')
