/*
  beijing.h - VSCP Beijing I/O module for the ESP32

  Ten I/O channels that can each be an input or an output. Inputs send
  On/Off, TurnOn/TurnOff and alarm events; outputs are set by register
  writes and the decision matrix and can pulse, give a short pulse and turn
  themselves off after a protection time. Register map, events and decision
  matrix are the same as on the CAN4VSCP Beijing module
  (https://github.com/grodansparadis/can4vscp-beijing), so the same tools and
  setups work.

  The node talks VSCP over one of two transports, selected in a register
  (page 0, register 48), with the init button or in menuconfig:

    CAN   - Level I node on a CAN4VSCP bus (125 kbit/s, nickname discovery)
    Wi-Fi - Level II node: VSCP link protocol, UDP, multicast and MQTT

  This file is part of the VSCP (https://www.vscp.org)

  The MIT License (MIT)
  Copyright (C) 2015-2026 Ake Hedman, the VSCP project <info@vscp.org>
*/

#ifndef _BEIJING_H_
#define _BEIJING_H_

#include <stdint.h>

#include <vscp.h>
#include <vscp-firmware-helper.h>

#define BEIJING_CHANNELS 10

// ---------------------------------------------------------------------------
//                                Registers
// ---------------------------------------------------------------------------
// Multi byte values are stored MSB first. [P] = saved in flash.

// * * * Page 0 * * *
#define REG0_ZONE            0  // Zone [P]
#define REG0_SUBZONE         1  // Subzone [P]
#define REG0_CH0_SUBZONE     2  // Subzone channel 0-9 (2-11) [P]
#define REG0_IO_DIRECTION_MSB 12 // Direction channel 8 (bit 0) and 9 (bit 1). 1 = input [P]
#define REG0_IO_DIRECTION_LSB 13 // Direction channel 0-7 (bit 0-7). 1 = input [P]
#define REG0_CH0_STATUS      14 // Status channel 0-9 (14-23). Not saved
#define REG0_CH0_OUTPUT_CTRL 24 // Output control channel 0-9 (24-33) [P]
#define REG0_CH0_INPUT_CTRL  34 // Input control channel 0-9 (34-43) [P]
#define REG0_MODULE_CTRL     44 // Module control [P]
#define REG0_STREAM_TIMING   45 // Seconds between I/O value events (0 = off) [P]
#define REG0_DEBOUNCE_COUNT  46 // Input debounce, 10 ms units; button input timing [P]
#define REG0_SHORT_PULSE     47 // Short pulse length in ms [P]
// ESP32 extensions
#define REG0_TRANSPORT       48 // 0 = CAN, 1 = Wi-Fi. Used after a restart [P]
#define REG0_COUNT           49

// * * * Page 1 * * *
#define REG1_CH0_PULSE_TIME   0  // 16-bit pulse time (s) channel 0-9 (0-19) [P]
#define REG1_CH0_PROTECT_TIME 20 // 16-bit protection time (s) channel 0-9 (20-39) [P]
#define REG1_COUNT            40

// * * * Page 2 * * *
#define BEIJING_DM_PAGE     2 // Decision matrix [P]
#define BEIJING_DM_OFFSET   0
#define BEIJING_DM_ROWS     8
#define BEIJING_DM_ROW_SIZE 8

#define BEIJING_PAGES 3

// Output control register bits (page 0, 24-33)
#define OUTPUT_CTRL_PULSE      0x01 // Pulse the output (pulse time in page 1)
#define OUTPUT_CTRL_ALARM      0x02 // Send an alarm when the protection timer turns the output off
#define OUTPUT_CTRL_PROTECTION 0x04 // Protection timer enabled
#define OUTPUT_CTRL_ONEVENT    0x08 // Send On when the output goes on
#define OUTPUT_CTRL_OFFEVENT   0x10 // Send Off when the output goes off
#define OUTPUT_CTRL_ENABLED    0x80 // Output enabled

// Input control register bits (page 0, 34-43)
#define INPUT_CTRL_EVENT_ON     0x01 // Send On/TurnOn when the input goes on
#define INPUT_CTRL_EVENT_OFF    0x02 // Send Off/TurnOff when the input goes off
#define INPUT_CTRL_EVENT_SELECT 0x04 // 0 = On/Off, 1 = TurnOn/TurnOff. Button mode: 0 = TurnOn, 1 = TurnOff
#define INPUT_CTRL_ALARM_LOW    0x08 // Alarm when the input goes low
#define INPUT_CTRL_ALARM_HIGH   0x10 // Alarm when the input goes high
#define INPUT_CTRL_ALARM_CONT   0x20 // Repeat the alarm every second while the condition is there
#define INPUT_CTRL_BUTTON       0x40 // Button input mode
#define INPUT_CTRL_ENABLED      0x80 // Input enabled

// Module control register bits (page 0, 44)
#define MODULE_CTRL_NO_REPEAT 0x01 // No repeated events from a held button
#define MODULE_CTRL_PULLUP    0x80 // Internal pull-ups on the inputs

// Alarm status bits (standard register 0x80)
#define ALARM_PROTECTION 0x01 // A protection timer turned an output off
#define ALARM_INPUT_HIGH 0x02 // An input with a high alarm went high
#define ALARM_INPUT_LOW  0x04 // An input with a low alarm went low

// Transports (page 0, register 48)
#define BEIJING_TRANSPORT_CAN  0
#define BEIJING_TRANSPORT_WIFI 1

// Defaults
#define DEFAULT_OUTPUT_CTRL  (OUTPUT_CTRL_ONEVENT | OUTPUT_CTRL_OFFEVENT | OUTPUT_CTRL_ENABLED)
#define DEFAULT_INPUT_CTRL   (INPUT_CTRL_EVENT_ON | INPUT_CTRL_EVENT_OFF | INPUT_CTRL_ENABLED)
#define DEFAULT_DEBOUNCE     3 // 30 ms
#define DEFAULT_SHORT_PULSE  2 // 2 ms

// Decision matrix actions (parameter = channel 0-9)
#define BEIJING_ACTION_NOOP       0 // No operation
#define BEIJING_ACTION_SET        1 // Output on
#define BEIJING_ACTION_CLR        2 // Output off
#define BEIJING_ACTION_PULSEON    3 // Start pulsing the output
#define BEIJING_ACTION_PULSEOFF   4 // Stop pulsing the output (it is left off)
#define BEIJING_ACTION_TOGGLE     5 // Toggle the output
#define BEIJING_ACTION_STATUS     6 // Send On/Off for the channel
#define BEIJING_ACTION_STATUSALL  7 // Send On/Off for all channels
#define BEIJING_ACTION_SHORTPULSE 8 // Short pulse on the output (length in page 0, 47)

// Timing
#define BEIJING_INPUT_TICK_MS  10  // Inputs are sampled this often
#define BEIJING_BUTTON_TICK_MS 100 // Button inputs are timed in these steps (as on the CAN4VSCP Beijing)

// Init button
#define BEIJING_BUTTON_NICKNAME_MS  2500  // Hold this long: new nickname (CAN)
#define BEIJING_BUTTON_TRANSPORT_MS 10000 // Hold this long: change transport and restart

// Registers are saved this long after the last change
#define BEIJING_SAVE_DELAY_MS 1000u

// ---------------------------------------------------------------------------
//                                VSCP core
// ---------------------------------------------------------------------------

/*!
  Load the saved registers. Must be called first.
  @return The transport to use (BEIJING_TRANSPORT_CAN or BEIJING_TRANSPORT_WIFI)
*/
int
vscp_core_init(void);

/*!
  Start the VSCP node: set up the I/O channels, LED and button and start the
  task that runs the VSCP firmware. All VSCP work (protocol, decision matrix,
  register access, I/O) is done in that task; the transports give it the
  events they receive with vscp_core_post().

  @param guid GUID of the node
*/
void
vscp_core_start(const uint8_t *guid);

/*!
  Give an event received by a transport to the node.

  @param pev Event (allocated with vscp_fwhlp_newEvent). On success the node
             owns it and deletes it; on an error the caller still owns it.
  @return VSCP_ERROR_SUCCESS or VSCP_ERROR_FIFO_FULL
*/
int
vscp_core_post(vscp_event_t *pev);

/*!
  @return The GUID of the node (16 bytes)
*/
const uint8_t *
vscp_core_guid(void);

/*!
  Set the IPv4 address of the node (Wi-Fi). Zero when there is no address.

  @param addr IPv4 address in network byte order (esp_ip4_addr_t.addr)
*/
void
vscp_core_set_ip(uint32_t addr);

/*!
  Save pending register changes and restart the node (from the core task).
*/
void
vscp_core_request_restart(void);

/*!
  @return The time as a VSCP timestamp: nanoseconds since 1970 when the time
          is set (SNTP), else nanoseconds since the start.
*/
uint64_t
vscp_core_timestamp_ns(void);

// ---------------------------------------------------------------------------
//                     Transports (events from the node)
// ---------------------------------------------------------------------------

// Wi-Fi. Each one copies the event if it wants it; the caller keeps ownership.
void
link_server_send_event(const vscp_event_t *pev);
void
udp_transport_send_event(const vscp_event_t *pev);
void
mqtt_transport_send_event(const vscp_event_t *pev);

void
link_server_start(void);
void
udp_transport_start(void);
void
mqtt_transport_start(void);

// CAN (CAN4VSCP, Level I)

/*!
  Start the TWAI (CAN) controller at 125 kbit/s and the receive task.
  Received VSCP frames are given to the node with vscp_core_post().
  @return 0 on success
*/
int
can_transport_start(void);

/*!
  Send a Level I event as a CAN4VSCP frame.
  @param pev Event (class < 512, at most 8 data bytes). The nickname is taken
             from GUID[15].
  @return VSCP_ERROR_SUCCESS, VSCP_ERROR_PARAMETER for an event that can not
          be sent on CAN or VSCP_ERROR_TIMEOUT when the send queue is full.
*/
int
can_transport_send_event(const vscp_event_t *pev);

#endif // _BEIJING_H_
