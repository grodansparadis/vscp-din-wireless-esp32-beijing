# Decision matrix

The decision matrix lets events from other nodes control the outputs. It has eight rows of eight bytes in page 2, registers 0-63, in the standard [Level I format](https://grodansparadis.github.io/vscp-doc-spec/#/./vscp_decision_matrix):

| Byte | Use |
| ---- | --- |
| 0 | Originating address (nickname on CAN; on Wi-Fi the last byte of the sender GUID) |
| 1 | Flags: bit 7 enabled, bit 6 check originating address, bit 4 check zone, bit 3 check subzone, bit 1 class mask bit 8, bit 0 class filter bit 8 |
| 2 | Class mask (low eight bits) |
| 3 | Class filter (low eight bits) |
| 4 | Type mask |
| 5 | Type filter |
| 6 | Action |
| 7 | Action parameter |

When zone and subzone are checked, byte 1 and byte 2 of the event must be the zone (page 0, 0) and subzone (page 0, 1) of the module, or 255 (all). CLASS1.PROTOCOL events are never used by the decision matrix. The same rows are used on CAN and Wi-Fi.

The easiest way to edit the decision matrix is [VSCP Works](https://grodansparadis.github.io/vscp-works-qt/#/), which reads the action names from the [MDF](https://github.com/grodansparadis/vscp-din-wireless-esp32-beijing/tree/main/mdf).

## Actions

The parameter is the channel, 0-9. The actions that change an output are only done for a channel that is an output with bit 7 (enable) set in its output control register; for other channels they do nothing.

| Action | Code | Description |
| ------ | ---- | ----------- |
| **NOOP** | 0 | No operation. |
| **SET** | 1 | Turn the output on. Restarts its protection timer. |
| **CLR** | 2 | Turn the output off. |
| **PULSEON** | 3 | Start a pulse train on the output: it starts off and changes state every pulse time (page 1). |
| **PULSEOFF** | 4 | Stop the pulse train. The output is left off. |
| **TOGGLE** | 5 | Turn the output on if it is off, off if it is on. |
| **STATUS** | 6 | Send CLASS1.INFORMATION, On (20, 3) or Off (20, 4) with the state of the channel, input or output. |
| **STATUSALL** | 7 | As STATUS for all ten channels, 0 to 9. The parameter is not used. |
| **SHORTPULSE** | 8 | Turn the output on for the short pulse time (page 0, register 47, ms), then off. |

See [Inputs and outputs](./io.md) for the events the outputs send.

## Example

Turn on channel 2 when the module gets CLASS1.CONTROL, TurnOn (30, 5) from any node:

| Register | Value | |
| -------- | ----- | - |
| 0 | 0x00 | Originating address (not checked) |
| 1 | 0x80 | Enabled. Set 0x98 to also check zone and subzone |
| 2 | 0xFF | Class mask |
| 3 | 0x1E | Class filter: 30, CLASS1.CONTROL |
| 4 | 0xFF | Type mask |
| 5 | 0x05 | Type filter: 5, TurnOn |
| 6 | 0x01 | SET |
| 7 | 0x02 | Channel 2 |

Another row with type filter 0x06 (TurnOff) and action 0x02 (CLR) turns it off again.

[filename](./bottom-copyright.md ':include')
