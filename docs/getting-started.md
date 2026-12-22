# Getting started

## You need

- The Beijing board, or an ESP32-S3 (or ESP32) DevKit with a CAN transceiver (CAN) or without one (Wi-Fi only).
- A +9 to +28 V DC power source. On a CAN4VSCP bus the module is powered over the bus.
- For CAN: at least one more CAN4VSCP node or a CAN interface on the bus, for example a [Frankfurt](https://github.com/grodansparadis/can4vscp-frankfurt-wifi) gateway or a USB CAN adapter. A single node can not talk by itself on a CAN bus.
- For Wi-Fi: a 2.4 GHz Wi-Fi network.
- A computer with [VSCP Works](https://github.com/grodansparadis/vscp-works-qt), the VSCP daemon or just `telnet`/`nc` (Wi-Fi).

## First start

1. [Build and flash the firmware](./firmware.md). Set the Wi-Fi network if you want to use Wi-Fi.
2. Power the module. The status LED shows what it does:

   | LED | CAN | Wi-Fi |
   | --- | --- | ----- |
   | Fast blink (100 ms) | Looking for a nickname | |
   | Slow blink (500 ms) | | Connecting to the Wi-Fi network |
   | On | Running | Connected |
   | Very fast blink (50 ms) | Init button held more than 10 s: release to change transport | same |

3. On **CAN** the module starts with nickname discovery the first time, as all CAN4VSCP modules. It keeps the nickname it gets.
4. On **Wi-Fi** the serial monitor shows the IP address, and the module answers on port 9598 (VSCP link protocol).

After the first start all ten channels are outputs and off, and send On/Off when they change. Set the channels you want as inputs in page 0, registers 12 (channel 8-9) and 13 (channel 0-7). See [Inputs and outputs](./io.md).

## Try it over Wi-Fi

```
$ telnet 192.168.1.50 9598
Welcome to the VSCP Beijing I/O module (ESP32)
...
+OK
user vscp
+OK - User name accepted, password please
pass secret
+OK - Ready to work.
```

Turn on channel 0 by writing 1 to its status register (page 0, register 14) on node 0x10, the default nickname on Wi-Fi:

```
send 0,0,11,0,,0,-,0x10,14,1
+OK - Success.
retr
```

The module answers with CLASS1.PROTOCOL, Read/Write response (0, 10) and sends CLASS1.INFORMATION, On (20, 3) with channel 0 in byte 0. Turn it off again with `send 0,0,11,0,,0,-,0x10,14,0`.

Make channel 9 an input (bit 1 of register 12) and watch it:

```
send 0,0,11,0,,0,-,0x10,12,2
rcvloop
```

Now On and Off events come when channel 9 goes high and low.

## Try it on CAN

Use VSCP Works with a CAN interface (or a Frankfurt gateway). *Scan* finds the module and loads the [MDF](https://github.com/grodansparadis/vscp-din-wireless-esp32-beijing/tree/main/mdf), so registers can be read and set by name. The node is a normal CAN4VSCP Level I node.

## Change the transport

Hold the init button for more than ten seconds (the LED blinks very fast) and release it. The module saves the other transport and restarts. Or write 0 (CAN) or 1 (Wi-Fi) to page 0 register 48 and restart the module. See [Transports](./transports.md).

[filename](./bottom-copyright.md ':include')
