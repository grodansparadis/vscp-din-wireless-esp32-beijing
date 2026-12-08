# FAQ - Frequently Asked Questions

**The LED keeps blinking fast on CAN.**
The module is looking for a nickname and gets no answer. Check that there is at least one more node on the bus, that the bus is terminated at both ends, and CANH/CANL.

**The LED blinks slowly.**
The transport is Wi-Fi and the module can not connect. Check the SSID and password in the firmware. To go back to CAN, hold the init button for more than ten seconds.

**Writing to a status register gives an error.**
The channel is an input, or bit 7 (enable) of its output control register is not set. Only enabled outputs can be set.

**An input does not send any events.**
Check that the channel is set as an input (page 0, registers 12-13), that bit 7 of its input control register is set, and that the input has a pull-up or is driven high and low. Without a pull-up an open input floats.

**My button sends events all the time while it is held.**
That is the repeat of button input mode. Set bit 0 of the module control register (page 0, register 44) to get one event for each press.

**Can I use the MDF of the CAN4VSCP Beijing?**
Yes, the registers are the same. The ESP32 MDF adds register 48 and has the descriptions and events corrected.

**Can I use both CAN and Wi-Fi at the same time?**
No, one transport at a time. To bridge a CAN4VSCP bus to Wi-Fi use a gateway such as the [Frankfurt Wi-Fi](https://github.com/grodansparadis/can4vscp-frankfurt-wifi).

**Why does the ESP32-C3 build have no status LED?**
The ESP32-C3 does not have enough GPIOs for ten channels, CAN, the init button and a LED. See [Hardware](./hardware.md).

**How do I update the firmware?**
Over USB or serial with `idf.py flash`. See [Building and flashing](./firmware.md).

[filename](./bottom-copyright.md ':include')
