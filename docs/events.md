# Events

## Events sent by the module

All channel events have the same data: **byte 0** the channel (0-9), **byte 1** the zone of the module (page 0, 0), **byte 2** the subzone of the channel (page 0, 2-11).

| Event | When |
| ----- | ---- |
| [CLASS1.INFORMATION (20), Type=3, On](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.information?id=type3) | An output went on (output control bit 3), an input went on (input control bit 0, bit 2 = 0), or the answer to the STATUS and STATUSALL actions for a channel that is on. |
| [CLASS1.INFORMATION (20), Type=4, Off](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.information?id=type4) | An output went off (output control bit 4), an input went off (input control bit 1, bit 2 = 0), or the answer to the STATUS and STATUSALL actions for a channel that is off. |
| [CLASS1.CONTROL (30), Type=5, TurnOn](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.control?id=type5) | An input went on (input control bits 0 and 2), or a button input is held (bit 6 set, bit 2 = 0). |
| [CLASS1.CONTROL (30), Type=6, TurnOff](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.control?id=type6) | An input went off (input control bits 1 and 2), or a button input is held (bits 6 and 2 set). |
| [CLASS1.ALARM (1), Type=2, Alarm occurred](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.alarm?id=type2) | An input alarm or a protection timer alarm. See [Alarms](./alarms.md). |
| [CLASS1.DATA (15), Type=1, I/O value](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.data?id=type1) | Every *n* seconds when page 0, register 45 is not zero. Other data, see below. |
| [CLASS1.INFORMATION (20), Type=9, Node heartbeat](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.information?id=type9) | Every minute (CAN). |
| [CLASS2.INFORMATION (1026), Type=2, Heartbeat](https://grodansparadis.github.io/vscp-doc-spec/#/./class2.information?id=type2) and [CLASS2.PROTOCOL (1024), Type=20, Capabilities](https://grodansparadis.github.io/vscp-doc-spec/#/./class2.protocol?id=type20) | Every minute (Wi-Fi). |
| CLASS1.PROTOCOL (0) responses | Answers to register read/write, *who is there*, decision matrix info, ... |

The events are sent only when the module is active (on CAN: when it has a nickname). Alarm events have the highest priority (0), the others normal priority (3).

### I/O value

| Byte | Content |
| ---- | ------- |
| 0 | Data coding 0x00: bits, unit 0, sensor 0 |
| 1 | **Bit 0** channel 8, **bit 1** channel 9, bit 2-7 zero |
| 2 | **Bit 0** channel 0 ... **bit 7** channel 7 |

A bit is 1 when the channel is on (an output that is on or an input that is high).

## Events the module acts on

All events go through the [decision matrix](./decisionmatrix.md). CLASS1.PROTOCOL events (register read/write, nickname handling, page read/write, *who is there*, decision matrix info, reset device, ...) are handled as the [VSCP specification](https://grodansparadis.github.io/vscp-doc-spec/#/./class1.protocol) says. On Wi-Fi also CLASS2.PROTOCOL register read/write.

[filename](./bottom-copyright.md ':include')
