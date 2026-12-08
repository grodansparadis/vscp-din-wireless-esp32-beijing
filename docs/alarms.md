# Alarms

The alarm status standard register (0x80) has one bit for each kind of alarm. A bit is set when the alarm happens, and the register is cleared when it is read.

| Bit | Description |
| --- | ----------- |
| 0 | Protection timer. A protection timer turned an output off. |
| 1 | High alarm. An input with bit 4 (alarm on high) in its input control register went high. |
| 2 | Low alarm. An input with bit 3 (alarm on low) in its input control register went low. |
| 3-7 | Reserved. |

## Alarm events

When an alarm happens the module also sends CLASS1.ALARM, Alarm occurred (1, 2) with the channel in byte 0, the zone of the module in byte 1 and the subzone of the channel in byte 2 (see [Events](./events.md)):

- **Input alarms** are sent when the input changes to the alarm state. With bit 5 (continuous alarm) of the input control register set, the alarm is sent again every second while the input stays in that state.
- **Protection timer alarms** are sent only when bit 1 of the output control register is set. The alarm register bit is set in any case.

See [Inputs and outputs](./io.md) for how the protection timer works.

[filename](./bottom-copyright.md ':include')
