/*
  beijing.c - VSCP Beijing I/O module for the ESP32: the node

  The VSCP firmware (vscp-firmware, vscp-firmware-level2.c) runs in one task,
  the VSCP core task. It runs as a Level I node when the transport is CAN
  (nickname discovery, CAN4VSCP frames) and as a Level II node when the
  transport is Wi-Fi. It handles the VSCP protocol (register read/write, ...),
  runs the decision matrix and does the Beijing work:

   - ten channels, each an input or an output (page 0, registers 12-13)
   - inputs: sampled every 10 ms and debounced. On/Off or TurnOn/TurnOff
     events on a change, high/low alarms, and a button mode that sends
     TurnOn or TurnOff while the input is held low
   - outputs: set by registers and the decision matrix. Pulse trains (page 1,
     pulse time), short pulses (ms) and a protection timer that turns an
     output off when it has not been set for a while
   - I/O value events (CLASS1.DATA) at a set interval

  Events from the transports come in through a queue (vscp_core_post) and
  events from the node are given to the active transport(s).

  This file is part of the VSCP (https://www.vscp.org)

  The MIT License (MIT)
  Copyright (C) 2015-2026 Ake Hedman, the VSCP project <info@vscp.org>
*/

#include <stdint.h>
#include <string.h>
#include <sys/time.h>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include <driver/gpio.h>
#include <esp_attr.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <nvs.h>
#include <sdkconfig.h>

#include "vscp-compiler.h"
#include "vscp-projdefs.h"

#include <vscp-class.h>
#include <vscp-crc.h>
#include <vscp-firmware-helper.h>
#include <vscp-firmware-level2.h>
#include <vscp-type.h>
#include <vscp.h>

#include "beijing.h"

static const char *TAG = "beijing";

#define CORE_QUEUE_SIZE    32
#define CORE_TASK_STACK    8192
#define CORE_TASK_PRIORITY 5
#define CORE_LOOP_MS       5 // Longest wait for an event; also the button poll interval

#define NVS_NAMESPACE "beijing"
#define NVS_KEY_REGS  "regs"
#define REGS_VERSION  1

#define NICKNAME_FREE 0xffff // No nickname (Level I nickname discovery)

#ifdef CONFIG_BEIJING_OUTPUT_ACTIVE_HIGH
#define OUTPUT_LEVEL(on) ((on) ? 1 : 0)
#else
#define OUTPUT_LEVEL(on) ((on) ? 0 : 1)
#endif

#ifdef CONFIG_BEIJING_INPUT_ACTIVE_HIGH
#define INPUT_ON(level) ((level) ? 1 : 0)
#else
#define INPUT_ON(level) ((level) ? 0 : 1)
#endif

// Saved registers. The register pages are kept as they are read and
// written (multi byte values MSB first). The status registers (page 0,
// 14-23) are not used here; they are read from the channels.
typedef struct {
  uint8_t version; // REGS_VERSION
  uint8_t pg0[REG0_COUNT];
  uint8_t pg1[REG1_COUNT];
  uint8_t dm[BEIJING_DM_ROWS * BEIJING_DM_ROW_SIZE];
  uint8_t user_id[5];
  uint16_t nickname;
} beijing_regs_t;

static beijing_regs_t s_regs;

// An I/O channel. Only used by the core task, except the short pulse bits.
typedef struct {
  uint8_t out;            // Output: 1 = on
  uint8_t in;             // Input: debounced state, 1 = on
  uint8_t in_cnt;         // Input: samples the input has differed from 'in'
  uint16_t btn_cnt;       // Button mode: 100 ms steps held low (up to 256)
  uint8_t btn_sent;       // Button mode: an event has been sent for this press
  uint8_t pulse_active;   // Output: pulse train running
  uint16_t pulse_timer;   // Output: seconds to the next pulse edge
  uint16_t protect_timer; // Output: seconds until the protection turns it off (0 = not running)
  esp_timer_handle_t short_timer;
} channel_t;

static channel_t s_ch[BEIJING_CHANNELS];
static const int s_gpio[BEIJING_CHANNELS] = {
  CONFIG_BEIJING_CH0_GPIO, CONFIG_BEIJING_CH1_GPIO, CONFIG_BEIJING_CH2_GPIO, CONFIG_BEIJING_CH3_GPIO,
  CONFIG_BEIJING_CH4_GPIO, CONFIG_BEIJING_CH5_GPIO, CONFIG_BEIJING_CH6_GPIO, CONFIG_BEIJING_CH7_GPIO,
  CONFIG_BEIJING_CH8_GPIO, CONFIG_BEIJING_CH9_GPIO
};

// Short pulses end in an esp_timer callback, so they can be shorter than the
// core task loop. Bit n = channel n. Changed under s_mux.
static portMUX_TYPE s_mux             = portMUX_INITIALIZER_UNLOCKED;
static volatile uint16_t s_short_armed = 0; // Short pulse running
static volatile uint16_t s_short_done  = 0; // Short pulse ended, Off event not sent yet
static int64_t s_short_end_us[BEIJING_CHANNELS]; // When the running short pulse ends

static uint8_t s_stream_seconds; // Seconds since the last I/O value event

static int s_transport;
static QueueHandle_t s_queue;
static vscp_frmw2_firmware_context_t s_fw;

static int s_save_pending;   // Registers changed and not saved yet
static uint32_t s_save_time; // Time of the last change
static volatile int s_restart_requested;
static volatile uint32_t s_ip_addr; // IPv4 address, network byte order (set by the Wi-Fi code)

// ****************************************************************************
//                                  Helpers
// ****************************************************************************

static uint32_t
millis(void)
{
  return (uint32_t) (esp_timer_get_time() / 1000);
}

static uint16_t
get_u16(const uint8_t *p)
{
  return (uint16_t) ((p[0] << 8) | p[1]);
}

uint64_t
vscp_core_timestamp_ns(void)
{
  struct timeval tv;
  gettimeofday(&tv, NULL);
  if (tv.tv_sec > 1600000000) { // The time is set (SNTP)
    return (uint64_t) tv.tv_sec * 1000000000ull + (uint64_t) tv.tv_usec * 1000ull;
  }
  return (uint64_t) esp_timer_get_time() * 1000ull;
}

const uint8_t *
vscp_core_guid(void)
{
  return s_fw.guid;
}

void
vscp_core_set_ip(uint32_t addr)
{
  s_ip_addr = addr; // Copied to the firmware context by the core task
}

void
vscp_core_request_restart(void)
{
  s_restart_requested = 1;
}

int
vscp_core_post(vscp_event_t *pev)
{
  if (NULL == pev) {
    return VSCP_ERROR_INVALID_POINTER;
  }
  if ((NULL == s_queue) || (pdTRUE != xQueueSend(s_queue, &pev, 0))) {
    return VSCP_ERROR_FIFO_FULL; // The caller still owns the event
  }
  return VSCP_ERROR_SUCCESS;
}

// * * * Register shortcuts * * *

static int
is_input(int i)
{
  uint16_t dir = ((uint16_t) s_regs.pg0[REG0_IO_DIRECTION_MSB] << 8) | s_regs.pg0[REG0_IO_DIRECTION_LSB];
  return (dir >> i) & 1;
}

static uint8_t
output_ctrl(int i)
{
  return s_regs.pg0[REG0_CH0_OUTPUT_CTRL + i];
}

static uint8_t
input_ctrl(int i)
{
  return s_regs.pg0[REG0_CH0_INPUT_CTRL + i];
}

static uint16_t
pulse_time(int i)
{
  return get_u16(&s_regs.pg1[REG1_CH0_PULSE_TIME + 2 * i]);
}

static uint16_t
protect_time(int i)
{
  return get_u16(&s_regs.pg1[REG1_CH0_PROTECT_TIME + 2 * i]);
}

// An output channel that is enabled
static int
output_usable(int i)
{
  return !is_input(i) && (output_ctrl(i) & OUTPUT_CTRL_ENABLED);
}

// Status of a channel as in the status registers: the output or the input, 1 = on
static uint8_t
channel_status(int i)
{
  return is_input(i) ? s_ch[i].in : s_ch[i].out;
}

// ****************************************************************************
//                              Saved registers
// ****************************************************************************

static void
regs_defaults(void)
{
  uint16_t nickname = s_regs.nickname;
  uint8_t transport = s_regs.pg0[REG0_TRANSPORT];
  int keep          = (REGS_VERSION == s_regs.version); // Restore defaults keeps nickname and transport

  memset(&s_regs, 0, sizeof(s_regs));
  s_regs.version = REGS_VERSION;
  for (int i = 0; i < BEIJING_CHANNELS; i++) {
    s_regs.pg0[REG0_CH0_SUBZONE + i]     = i;
    s_regs.pg0[REG0_CH0_OUTPUT_CTRL + i] = DEFAULT_OUTPUT_CTRL;
    s_regs.pg0[REG0_CH0_INPUT_CTRL + i]  = DEFAULT_INPUT_CTRL;
  }
  // All channels are outputs, as on the CAN4VSCP Beijing
  s_regs.pg0[REG0_IO_DIRECTION_MSB] = 0;
  s_regs.pg0[REG0_IO_DIRECTION_LSB] = 0;
  s_regs.pg0[REG0_DEBOUNCE_COUNT]   = DEFAULT_DEBOUNCE;
  s_regs.pg0[REG0_SHORT_PULSE]      = DEFAULT_SHORT_PULSE;

  if (keep) {
    s_regs.nickname            = nickname;
    s_regs.pg0[REG0_TRANSPORT] = transport;
  }
  else {
    s_regs.nickname = NICKNAME_FREE;
#ifdef CONFIG_BEIJING_TRANSPORT_DEFAULT_WIFI
    s_regs.pg0[REG0_TRANSPORT] = BEIJING_TRANSPORT_WIFI;
#else
    s_regs.pg0[REG0_TRANSPORT] = BEIJING_TRANSPORT_CAN;
#endif
  }
}

static void
regs_load(void)
{
  nvs_handle_t h;
  size_t size = sizeof(s_regs);
  if ((ESP_OK == nvs_open(NVS_NAMESPACE, NVS_READONLY, &h))) {
    esp_err_t rv = nvs_get_blob(h, NVS_KEY_REGS, &s_regs, &size);
    nvs_close(h);
    if ((ESP_OK == rv) && (sizeof(s_regs) == size) && (REGS_VERSION == s_regs.version)) {
      return;
    }
  }
  ESP_LOGI(TAG, "No saved registers, using the defaults");
  memset(&s_regs, 0, sizeof(s_regs));
  regs_defaults();
}

static void
regs_save(void)
{
  nvs_handle_t h;
  s_save_pending = 0;
  if (ESP_OK != nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h)) {
    ESP_LOGE(TAG, "Failed to open NVS");
    return;
  }
  if ((ESP_OK != nvs_set_blob(h, NVS_KEY_REGS, &s_regs, sizeof(s_regs))) || (ESP_OK != nvs_commit(h))) {
    ESP_LOGE(TAG, "Failed to save the registers");
  }
  nvs_close(h);
}

// Saved a little later, so a burst of register writes is one save
static void
regs_changed(void)
{
  s_save_pending = 1;
  s_save_time    = millis();
}

// Copy the saved values the firmware keeps in its context
static void
regs_to_context(void)
{
  s_fw.zone    = s_regs.pg0[REG0_ZONE];
  s_fw.subzone = s_regs.pg0[REG0_SUBZONE];
  memcpy(s_fw.userId, s_regs.user_id, sizeof(s_fw.userId));
  s_fw.nickname = s_regs.nickname;
  if ((BEIJING_TRANSPORT_WIFI == s_transport) && (NICKNAME_FREE == s_fw.nickname)) {
    // Level II has no nickname discovery; CLASS1.PROTOCOL register access uses this one
    s_fw.nickname = CONFIG_BEIJING_WIFI_NICKNAME;
  }
}

// ****************************************************************************
//                                  Events
// ****************************************************************************

static int
send_event(uint16_t vscp_class, uint16_t vscp_type, uint8_t priority, const uint8_t *pdata, uint8_t size)
{
  vscp_event_t ev;
  memset(&ev, 0, sizeof(ev));

  // Not before the node has a nickname (Level I)
  if (FRMW2_STATE_ACTIVE != s_fw.state) {
    return VSCP_ERROR_NOT_SUPPORTED;
  }

  if (VSCP_ERROR_SUCCESS != vscp_frmw2_setup_event(&s_fw, &ev, size)) { // Header, GUID, time, data buffer
    return VSCP_ERROR_MEMORY;
  }
  ev.head       = (ev.head & ~VSCP_HEADER_PRIORITY_MASK) | (priority & VSCP_HEADER_PRIORITY_MASK);
  ev.vscp_class = vscp_class;
  ev.vscp_type  = vscp_type;
  if (size) {
    memcpy(ev.pdata, pdata, size);
  }
  int rv = s_fw.ops->send_event(&s_fw, &ev);
  free(ev.pdata);
  return rv;
}

// Event about a channel: index = channel, zone, subzone of the channel
static void
send_channel_event(int i, uint16_t vscp_class, uint8_t vscp_type)
{
  uint8_t data[3];
  data[0] = (uint8_t) i;
  data[1] = s_regs.pg0[REG0_ZONE];
  data[2] = s_regs.pg0[REG0_CH0_SUBZONE + i];
  send_event(vscp_class,
             vscp_type,
             (VSCP_CLASS1_ALARM == vscp_class) ? VSCP_PRIORITY_HIGH : VSCP_PRIORITY_NORMAL,
             data,
             sizeof(data));
}

// CLASS1.ALARM, Alarm occurred, and the bit in the alarm status register
static void
send_alarm(int i, uint8_t alarm_bit)
{
  s_fw.alarm_status |= alarm_bit;
  send_channel_event(i, VSCP_CLASS1_ALARM, VSCP_TYPE_ALARM_ALARM);
}

// CLASS1.INFORMATION, On or Off for the current state of a channel
static void
send_status(int i)
{
  send_channel_event(i,
                     VSCP_CLASS1_INFORMATION,
                     channel_status(i) ? VSCP_TYPE_INFORMATION_ON : VSCP_TYPE_INFORMATION_OFF);
}

// CLASS1.DATA, I/O value: data coding (bits), channel 8-9, channel 0-7
static void
send_io_value(void)
{
  uint8_t data[3] = { 0, 0, 0 };
  for (int i = 0; i < BEIJING_CHANNELS; i++) {
    if (channel_status(i)) {
      if (i < 8) {
        data[2] |= (1 << i);
      }
      else {
        data[1] |= (1 << (i - 8));
      }
    }
  }
  send_event(VSCP_CLASS1_DATA, VSCP_TYPE_DATA_IO, VSCP_PRIORITY_NORMAL, data, sizeof(data));
}

// ****************************************************************************
//                                  Outputs
// ****************************************************************************

// The end of a short pulse (esp_timer task)
static void
short_timer_cb(void *arg)
{
  int i         = (int) (intptr_t) arg;
  uint16_t mask = (uint16_t) (1u << i);
  int64_t now   = esp_timer_get_time();

  portENTER_CRITICAL(&s_mux);
  // A late callback of an earlier pulse (stopped while it was running) must
  // not end a new pulse: the time must have come for the pulse that is armed.
  if ((s_short_armed & mask) && (now >= s_short_end_us[i])) {
    s_short_armed &= ~mask;
    gpio_set_level(s_gpio[i], OUTPUT_LEVEL(0));
    s_short_done |= mask;
  }
  portEXIT_CRITICAL(&s_mux);
}

// Short pulses that ended: the output is off, send Off
static void
short_done_work(void)
{
  portENTER_CRITICAL(&s_mux);
  uint16_t done = s_short_done;
  s_short_done  = 0;
  portEXIT_CRITICAL(&s_mux);

  for (int i = 0; done && (i < BEIJING_CHANNELS); i++) {
    if (done & (1u << i)) {
      s_ch[i].out           = 0;
      s_ch[i].protect_timer = 0;
      if (output_ctrl(i) & OUTPUT_CTRL_OFFEVENT) {
        send_channel_event(i, VSCP_CLASS1_INFORMATION, VSCP_TYPE_INFORMATION_OFF);
      }
    }
  }
}

// Stop a short pulse that is running (before the output is set some other way)
static void
short_cancel(int i)
{
  uint16_t mask = (uint16_t) (1u << i);
  if (s_ch[i].short_timer) {
    esp_timer_stop(s_ch[i].short_timer); // Fails when it is not running; that is fine
  }
  portENTER_CRITICAL(&s_mux);
  s_short_armed &= ~mask;
  portEXIT_CRITICAL(&s_mux);
  short_done_work(); // If it ended just now, its Off comes first
}

// Start the protection timer if it is enabled for the channel
static void
protect_reload(int i)
{
  s_ch[i].protect_timer = (output_ctrl(i) & OUTPUT_CTRL_PROTECTION) ? protect_time(i) : 0;
}

/*
  Set an output. Sends On/Off (if enabled in the output control register)
  when the state changes. Setting it on (again) restarts the protection timer.
  @return Non zero if the state changed
*/
static int
output_set(int i, int on)
{
  if (is_input(i)) {
    return 0;
  }
  short_cancel(i);

  on          = on ? 1 : 0;
  int changed = (s_ch[i].out != on);
  s_ch[i].out = on;
  gpio_set_level(s_gpio[i], OUTPUT_LEVEL(on));

  if (on) {
    protect_reload(i);
  }
  else {
    s_ch[i].protect_timer = 0;
  }

  if (changed) {
    uint8_t ctrl = output_ctrl(i);
    if (on && (ctrl & OUTPUT_CTRL_ONEVENT)) {
      send_channel_event(i, VSCP_CLASS1_INFORMATION, VSCP_TYPE_INFORMATION_ON);
    }
    else if (!on && (ctrl & OUTPUT_CTRL_OFFEVENT)) {
      send_channel_event(i, VSCP_CLASS1_INFORMATION, VSCP_TYPE_INFORMATION_OFF);
    }
  }
  return changed;
}

// Start a pulse train: the output starts off and changes every pulse time seconds
static void
pulse_start(int i)
{
  output_set(i, 0);
  s_ch[i].pulse_active = 1;
  s_ch[i].pulse_timer  = pulse_time(i);
}

// Stop a pulse train; the output is left off
static void
pulse_stop(int i)
{
  s_ch[i].pulse_active = 0;
  s_ch[i].pulse_timer  = 0;
  output_set(i, 0);
}

// Short pulse: on for page 0 register 47 ms. 0 ms = as short as possible.
static void
short_pulse(int i)
{
  uint8_t ms = s_regs.pg0[REG0_SHORT_PULSE];

  if ((0 == ms) || (NULL == s_ch[i].short_timer)) {
    output_set(i, 1);
    output_set(i, 0);
    return;
  }

  output_set(i, 1);
  portENTER_CRITICAL(&s_mux);
  s_short_end_us[i] = esp_timer_get_time() + (int64_t) ms * 1000;
  s_short_armed |= (uint16_t) (1u << i);
  portEXIT_CRITICAL(&s_mux);
  esp_timer_start_once(s_ch[i].short_timer, (uint64_t) ms * 1000);
}

// ****************************************************************************
//                                  Inputs
// ****************************************************************************

static int
input_read(int i)
{
  return INPUT_ON(gpio_get_level(s_gpio[i]));
}

// An input changed state (after the debounce)
static void
input_changed(int i)
{
  uint8_t ctrl = input_ctrl(i);
  uint8_t on   = s_ch[i].in;

  if (!(ctrl & INPUT_CTRL_ENABLED)) {
    return;
  }

  // On/Off or TurnOn/TurnOff. Not in button mode, it has its own events.
  if (!(ctrl & INPUT_CTRL_BUTTON)) {
    if (on && (ctrl & INPUT_CTRL_EVENT_ON)) {
      if (ctrl & INPUT_CTRL_EVENT_SELECT) {
        send_channel_event(i, VSCP_CLASS1_CONTROL, VSCP_TYPE_CONTROL_TURNON);
      }
      else {
        send_channel_event(i, VSCP_CLASS1_INFORMATION, VSCP_TYPE_INFORMATION_ON);
      }
    }
    else if (!on && (ctrl & INPUT_CTRL_EVENT_OFF)) {
      if (ctrl & INPUT_CTRL_EVENT_SELECT) {
        send_channel_event(i, VSCP_CLASS1_CONTROL, VSCP_TYPE_CONTROL_TURNOFF);
      }
      else {
        send_channel_event(i, VSCP_CLASS1_INFORMATION, VSCP_TYPE_INFORMATION_OFF);
      }
    }
  }

  if (on && (ctrl & INPUT_CTRL_ALARM_HIGH)) {
    send_alarm(i, ALARM_INPUT_HIGH);
  }
  else if (!on && (ctrl & INPUT_CTRL_ALARM_LOW)) {
    send_alarm(i, ALARM_INPUT_LOW);
  }
}

// Every 10 ms. A change counts when it has been there for the debounce time
// (page 0, 46, in 10 ms steps).
static void
input_tick(void)
{
  uint8_t samples = s_regs.pg0[REG0_DEBOUNCE_COUNT] ? s_regs.pg0[REG0_DEBOUNCE_COUNT] : 1;

  for (int i = 0; i < BEIJING_CHANNELS; i++) {
    if (!is_input(i)) {
      continue;
    }
    uint8_t on = (uint8_t) input_read(i);
    if (on == s_ch[i].in) {
      s_ch[i].in_cnt = 0;
    }
    else if (++s_ch[i].in_cnt >= samples) {
      s_ch[i].in     = on;
      s_ch[i].in_cnt = 0;
      input_changed(i);
    }
  }
}

/*
  Every 100 ms. Button input mode as on the CAN4VSCP Beijing: while the input
  is held low, TurnOn (or TurnOff) is sent every (debounce + 1) * 100 ms; the
  first one after that time. With repeats off (module control bit 0) only the
  first one is sent.
*/
static void
button_tick(void)
{
  uint8_t steps     = s_regs.pg0[REG0_DEBOUNCE_COUNT];
  int repeat        = !(s_regs.pg0[REG0_MODULE_CTRL] & MODULE_CTRL_NO_REPEAT);

  for (int i = 0; i < BEIJING_CHANNELS; i++) {
    uint8_t ctrl = input_ctrl(i);
    if (!is_input(i) || ((INPUT_CTRL_BUTTON | INPUT_CTRL_ENABLED) != (ctrl & (INPUT_CTRL_BUTTON | INPUT_CTRL_ENABLED)))) {
      continue;
    }
    if (0 == gpio_get_level(s_gpio[i])) { // Pressed
      if (++s_ch[i].btn_cnt > steps) {
        s_ch[i].btn_cnt = 0;
        if (repeat || !s_ch[i].btn_sent) {
          send_channel_event(i,
                             VSCP_CLASS1_CONTROL,
                             (ctrl & INPUT_CTRL_EVENT_SELECT) ? VSCP_TYPE_CONTROL_TURNOFF : VSCP_TYPE_CONTROL_TURNON);
          s_ch[i].btn_sent = 1;
        }
      }
    }
    else {
      s_ch[i].btn_cnt  = 0;
      s_ch[i].btn_sent = 0;
    }
  }
}

static void
inputs_work(void)
{
  static uint32_t last_tick = 0;
  static uint8_t ticks      = 0;
  uint32_t now              = millis();

  if ((now - last_tick) > 100) {
    last_tick = now - BEIJING_INPUT_TICK_MS; // Far behind (or the first time): do not catch up
  }
  while ((now - last_tick) >= BEIJING_INPUT_TICK_MS) {
    last_tick += BEIJING_INPUT_TICK_MS;
    input_tick();
    if (++ticks >= (BEIJING_BUTTON_TICK_MS / BEIJING_INPUT_TICK_MS)) {
      ticks = 0;
      button_tick();
    }
  }
}

// ****************************************************************************
//                              Channel setup
// ****************************************************************************

static void
input_pull_set(int i)
{
  gpio_set_pull_mode(s_gpio[i],
                     (s_regs.pg0[REG0_MODULE_CTRL] & MODULE_CTRL_PULLUP) ? GPIO_PULLUP_ONLY : GPIO_FLOATING);
}

// Set up a channel as its direction says. Outputs start off; inputs start
// in the state they have (no event).
static void
channel_setup(int i)
{
  short_cancel(i);
  s_ch[i].out           = 0;
  s_ch[i].pulse_active  = 0;
  s_ch[i].pulse_timer   = 0;
  s_ch[i].protect_timer = 0;
  s_ch[i].in_cnt        = 0;
  s_ch[i].btn_cnt       = 0;
  s_ch[i].btn_sent      = 0;

  if (is_input(i)) {
    gpio_config_t io_conf = {
      .pin_bit_mask = 1ULL << s_gpio[i],
      .mode         = GPIO_MODE_INPUT,
      .pull_up_en   = (s_regs.pg0[REG0_MODULE_CTRL] & MODULE_CTRL_PULLUP) ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    s_ch[i].in = (uint8_t) input_read(i);
  }
  else {
    gpio_set_level(s_gpio[i], OUTPUT_LEVEL(0)); // Off before it is driven
    gpio_config_t io_conf = {
      .pin_bit_mask = 1ULL << s_gpio[i],
      .mode         = GPIO_MODE_INPUT_OUTPUT,
      .pull_up_en   = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    gpio_set_level(s_gpio[i], OUTPUT_LEVEL(0));
    s_ch[i].in = 0;
    // Outputs with the pulse bit set pulse from the start, as on the CAN4VSCP Beijing
    if ((output_ctrl(i) & OUTPUT_CTRL_ENABLED) && (output_ctrl(i) & OUTPUT_CTRL_PULSE)) {
      pulse_start(i);
    }
  }
}

static void
channels_init(void)
{
  for (int i = 0; i < BEIJING_CHANNELS; i++) {
    if (NULL == s_ch[i].short_timer) {
      const esp_timer_create_args_t args = {
        .callback        = short_timer_cb,
        .arg             = (void *) (intptr_t) i,
        .dispatch_method = ESP_TIMER_TASK,
        .name            = "short-pulse",
      };
      if (ESP_OK != esp_timer_create(&args, &s_ch[i].short_timer)) {
        s_ch[i].short_timer = NULL; // Short pulses are then as short as possible
      }
    }
    channel_setup(i);
  }
}

// The direction registers were written: set up the channels that changed
static void
directions_changed(uint16_t old_dir)
{
  uint16_t dir = ((uint16_t) s_regs.pg0[REG0_IO_DIRECTION_MSB] << 8) | s_regs.pg0[REG0_IO_DIRECTION_LSB];
  for (int i = 0; i < BEIJING_CHANNELS; i++) {
    if (((dir ^ old_dir) >> i) & 1) {
      ESP_LOGI(TAG, "Channel %d is now an %s", i, ((dir >> i) & 1) ? "input" : "output");
      channel_setup(i);
    }
  }
}

// ****************************************************************************
//                              One second work
// ****************************************************************************

static void
one_second_work(void)
{
  for (int i = 0; i < BEIJING_CHANNELS; i++) {

    if (is_input(i)) {
      // * * * Continuous alarm: every second while the condition is there * * *
      uint8_t ctrl = input_ctrl(i);
      if ((ctrl & INPUT_CTRL_ENABLED) && (ctrl & INPUT_CTRL_ALARM_CONT)) {
        if (s_ch[i].in && (ctrl & INPUT_CTRL_ALARM_HIGH)) {
          send_alarm(i, ALARM_INPUT_HIGH);
        }
        else if (!s_ch[i].in && (ctrl & INPUT_CTRL_ALARM_LOW)) {
          send_alarm(i, ALARM_INPUT_LOW);
        }
      }
      continue;
    }

    if (!output_usable(i)) {
      continue;
    }
    uint8_t ctrl = output_ctrl(i);

    // * * * Protection timer: turn the output off if it is not set on again in time * * *
    if (s_ch[i].out && (ctrl & OUTPUT_CTRL_PROTECTION) && s_ch[i].protect_timer) {
      if (0 == --s_ch[i].protect_timer) {
        ESP_LOGW(TAG, "Protection time for channel %d: output off", i);
        s_ch[i].pulse_active = 0;
        output_set(i, 0);
        if (ctrl & OUTPUT_CTRL_ALARM) {
          send_alarm(i, ALARM_PROTECTION);
        }
        else {
          s_fw.alarm_status |= ALARM_PROTECTION;
        }
      }
    }

    // * * * Pulse train * * *
    if (s_ch[i].pulse_active) {
      uint16_t t = pulse_time(i);
      if (0 == t) {
        s_ch[i].pulse_timer = 0; // No pulse time (yet)
      }
      else if (0 == s_ch[i].pulse_timer) {
        s_ch[i].pulse_timer = t; // The pulse time was set after the start
      }
      else if (0 == --s_ch[i].pulse_timer) {
        output_set(i, !s_ch[i].out);
        s_ch[i].pulse_timer = t;
      }
    }
  }

  // * * * I/O value event every n seconds (page 0, 45) * * *
  if (s_regs.pg0[REG0_STREAM_TIMING]) {
    if (++s_stream_seconds >= s_regs.pg0[REG0_STREAM_TIMING]) {
      s_stream_seconds = 0;
      send_io_value();
    }
  }
  else {
    s_stream_seconds = 0;
  }
}

// ****************************************************************************
//                         Status LED and init button
// ****************************************************************************

static void
led_set(int on)
{
#if CONFIG_BEIJING_STATUS_LED_GPIO >= 0
#ifdef CONFIG_BEIJING_STATUS_LED_ACTIVE_HIGH
  gpio_set_level(CONFIG_BEIJING_STATUS_LED_GPIO, on ? 1 : 0);
#else
  gpio_set_level(CONFIG_BEIJING_STATUS_LED_GPIO, on ? 0 : 1);
#endif
#else
  (void) on;
#endif
}

static void
led_work(int button_long)
{
  uint32_t now = millis();
  uint32_t period;

  if (button_long) {
    period = 50; // The button has been held long enough to change transport
  }
  else if (BEIJING_TRANSPORT_CAN == s_transport) {
    if (FRMW2_STATE_ACTIVE == s_fw.state) {
      led_set(1);
      return;
    }
    if (FRMW2_STATE_ERROR == s_fw.state) {
      led_set(0);
      return;
    }
    period = 100; // Nickname discovery
  }
  else {
    if (s_ip_addr) {
      led_set(1);
      return;
    }
    period = 500; // Connecting to Wi-Fi
  }
  led_set((now / period) & 1);
}

// Restart with the other transport
static void
toggle_transport(void)
{
  s_regs.pg0[REG0_TRANSPORT] =
    (BEIJING_TRANSPORT_CAN == s_regs.pg0[REG0_TRANSPORT]) ? BEIJING_TRANSPORT_WIFI : BEIJING_TRANSPORT_CAN;
  ESP_LOGW(TAG, "Transport changed to %s", (BEIJING_TRANSPORT_CAN == s_regs.pg0[REG0_TRANSPORT]) ? "CAN" : "Wi-Fi");
  regs_changed();
  vscp_core_request_restart();
}

// Polled and debounced. Pressed = low.
static int
button_work(void)
{
  static int stable = 0, last = 0, count = 0;
  static uint32_t pressed_at = 0;

  int pressed = (0 == gpio_get_level(CONFIG_BEIJING_INIT_BUTTON_GPIO));
  if (pressed != last) {
    last  = pressed;
    count = 0;
  }
  else if ((pressed != stable) && (++count >= 3)) {
    stable = pressed;
    if (pressed) {
      pressed_at = millis();
    }
    else {
      uint32_t held = millis() - pressed_at;
      if (held >= BEIJING_BUTTON_TRANSPORT_MS) {
        toggle_transport();
      }
      else if (held >= BEIJING_BUTTON_NICKNAME_MS) {
        if (BEIJING_TRANSPORT_CAN == s_transport) {
          // As on the CAN4VSCP modules: drop the nickname and find a new one
          ESP_LOGI(TAG, "Init button: new nickname discovery");
          s_fw.nickname = NICKNAME_FREE;
          vscp_frmw2_init(&s_fw);
        }
        else {
          ESP_LOGI(TAG, "Init button: no nickname discovery on Wi-Fi");
        }
      }
    }
  }
  return stable && ((millis() - pressed_at) >= BEIJING_BUTTON_TRANSPORT_MS);
}

// ****************************************************************************
//                         Level II firmware callbacks
// ****************************************************************************

static uint32_t
cb_get_milliseconds(vscp_frmw2_firmware_context_t *pctx)
{
  return millis();
}

static uint64_t
cb_get_timestamp(vscp_frmw2_firmware_context_t *pctx)
{
  return (uint64_t) esp_timer_get_time(); // Microseconds (used for short delays)
}

// An event from the node: give it to the transport(s) (they copy it)
static int
cb_send_event(vscp_frmw2_firmware_context_t *pctx, vscp_event_t *pev)
{
  if (NULL == pev) {
    return VSCP_ERROR_INVALID_POINTER;
  }
  if (BEIJING_TRANSPORT_CAN == s_transport) {
    return can_transport_send_event(pev);
  }
  link_server_send_event(pev);
  udp_transport_send_event(pev);
  mqtt_transport_send_event(pev);
  return VSCP_ERROR_SUCCESS;
}

static int
cb_dm_action(vscp_frmw2_firmware_context_t *pctx, const vscp_event_t *pev, uint8_t action, const uint8_t *pparam)
{
  const uint8_t ch = (NULL != pparam) ? pparam[0] : 0;

  // Protocol events are not for the decision matrix
  if ((VSCP_CLASS1_PROTOCOL == pctx->vscp_class) || (VSCP_CLASS2_PROTOCOL == pctx->vscp_class)) {
    return VSCP_ERROR_SUCCESS;
  }

  if (BEIJING_ACTION_NOOP == action) {
    return VSCP_ERROR_SUCCESS;
  }

  if (BEIJING_ACTION_STATUSALL == action) {
    for (int i = 0; i < BEIJING_CHANNELS; i++) {
      send_status(i);
    }
    return VSCP_ERROR_SUCCESS;
  }

  if (ch >= BEIJING_CHANNELS) {
    ESP_LOGW(TAG, "Decision matrix action %d: no channel %d", action, ch);
    return VSCP_ERROR_SUCCESS; // Let the other rows run
  }

  if (BEIJING_ACTION_STATUS == action) {
    send_status(ch);
    return VSCP_ERROR_SUCCESS;
  }

  // The other actions are for enabled outputs
  if (!output_usable(ch)) {
    ESP_LOGW(TAG, "Decision matrix action %d: channel %d is not an enabled output", action, ch);
    return VSCP_ERROR_SUCCESS;
  }

  ESP_LOGI(TAG, "Decision matrix action %d channel %d", action, ch);

  switch (action) {
    case BEIJING_ACTION_SET:
      output_set(ch, 1);
      break;
    case BEIJING_ACTION_CLR:
      output_set(ch, 0);
      break;
    case BEIJING_ACTION_PULSEON:
      pulse_start(ch);
      break;
    case BEIJING_ACTION_PULSEOFF:
      pulse_stop(ch);
      break;
    case BEIJING_ACTION_TOGGLE:
      output_set(ch, !s_ch[ch].out);
      break;
    case BEIJING_ACTION_SHORTPULSE:
      short_pulse(ch);
      break;
    default:
      break; // Unknown actions do nothing
  }
  return VSCP_ERROR_SUCCESS;
}

static int
cb_segment_ctrl_heartbeat(vscp_frmw2_firmware_context_t *pctx, uint16_t segcrc, uint32_t time)
{
  return VSCP_ERROR_SUCCESS; // Not used on this node
}

static int
cb_report_events_of_interest(vscp_frmw2_firmware_context_t *pctx)
{
  return VSCP_ERROR_SUCCESS; // Interested in all events
}

static int
cb_set_event_time(vscp_frmw2_firmware_context_t *pctx, vscp_event_t *pev)
{
  if (NULL == pev) {
    return VSCP_ERROR_INVALID_POINTER;
  }
  pev->head |= VSCP_HEADER16_FRAME_VERSION_UNIX_NS;
  pev->timestamp_ns = vscp_core_timestamp_ns();
  return VSCP_ERROR_SUCCESS;
}

static int
cb_get_ip_addr(vscp_frmw2_firmware_context_t *pctx, uint8_t *ip, uint8_t size)
{
  if ((NULL == ip) || (size < 4)) {
    return VSCP_ERROR_INVALID_POINTER;
  }
  memset(ip, 0, size);
  uint32_t addr = s_ip_addr;
  memcpy(ip, &addr, 4); // Network byte order
  return addr ? VSCP_ERROR_SUCCESS : VSCP_ERROR_ERROR;
}

// Level I clients select the page with the page select registers. Level II
// clients can also use a flat address: page * 256 + register.
static void
reg_address(uint16_t *ppage, uint32_t *preg)
{
  if (*preg > 0xff) {
    *ppage = (uint16_t) (*preg >> 8);
    *preg &= 0xff;
  }
}

static int
cb_read_reg(vscp_frmw2_firmware_context_t *pctx, uint16_t page, uint32_t reg, uint8_t *pval)
{
  if (NULL == pval) {
    return VSCP_ERROR_INVALID_POINTER;
  }
  reg_address(&page, &reg);
  *pval = 0;

  switch (page) {

    case 0:
      if ((reg >= REG0_CH0_STATUS) && (reg < REG0_CH0_STATUS + BEIJING_CHANNELS)) {
        *pval = channel_status(reg - REG0_CH0_STATUS);
      }
      else if (reg < REG0_COUNT) {
        *pval = s_regs.pg0[reg];
      }
      else {
        return VSCP_ERROR_INDEX_OOB;
      }
      break;

    case 1:
      if (reg >= REG1_COUNT) {
        return VSCP_ERROR_INDEX_OOB;
      }
      *pval = s_regs.pg1[reg];
      break;

    case BEIJING_DM_PAGE:
      if (reg >= sizeof(s_regs.dm)) {
        return VSCP_ERROR_INDEX_OOB;
      }
      *pval = s_regs.dm[reg];
      break;

    default:
      return VSCP_ERROR_INDEX_OOB;
  }
  return VSCP_ERROR_SUCCESS;
}

// Output control register written
static void
output_ctrl_changed(int i, uint8_t old)
{
  uint8_t val = output_ctrl(i);
  if (is_input(i)) {
    return;
  }
  // Disabled: off, so it can not be left on with no way to turn it off
  if (!(val & OUTPUT_CTRL_ENABLED)) {
    if (old & OUTPUT_CTRL_ENABLED) {
      pulse_stop(i);
    }
    return;
  }
  // Pulse bit: start or stop the pulse train
  if ((val & OUTPUT_CTRL_PULSE) && !s_ch[i].pulse_active) {
    pulse_start(i);
  }
  else if (!(val & OUTPUT_CTRL_PULSE) && s_ch[i].pulse_active) {
    pulse_stop(i);
  }
  // Protection timer: stop it, or start it for an output that is on
  if (!(val & OUTPUT_CTRL_PROTECTION)) {
    s_ch[i].protect_timer = 0;
  }
  else if (s_ch[i].out && !(old & OUTPUT_CTRL_PROTECTION)) {
    protect_reload(i);
  }
}

static int
cb_write_reg(vscp_frmw2_firmware_context_t *pctx, uint16_t page, uint32_t reg, uint8_t val)
{
  reg_address(&page, &reg);

  switch (page) {

    case 0:
      if (REG0_ZONE == reg) {
        s_regs.pg0[reg] = pctx->zone = val; // The firmware uses its copy for the decision matrix
      }
      else if (REG0_SUBZONE == reg) {
        s_regs.pg0[reg] = pctx->subzone = val;
      }
      else if ((REG0_IO_DIRECTION_MSB == reg) || (REG0_IO_DIRECTION_LSB == reg)) {
        uint16_t old_dir =
          ((uint16_t) s_regs.pg0[REG0_IO_DIRECTION_MSB] << 8) | s_regs.pg0[REG0_IO_DIRECTION_LSB];
        s_regs.pg0[reg] = (REG0_IO_DIRECTION_MSB == reg) ? (val & 0x03) : val;
        directions_changed(old_dir);
      }
      else if ((reg >= REG0_CH0_STATUS) && (reg < REG0_CH0_STATUS + BEIJING_CHANNELS)) {
        int i = reg - REG0_CH0_STATUS;
        if ((val > 1) || !output_usable(i)) {
          return VSCP_ERROR_PARAMETER; // Inputs and disabled outputs can not be set
        }
        s_ch[i].pulse_active = 0; // A write ends a pulse train
        output_set(i, val);
        return VSCP_ERROR_SUCCESS; // Not saved
      }
      else if ((reg >= REG0_CH0_OUTPUT_CTRL) && (reg < REG0_CH0_OUTPUT_CTRL + BEIJING_CHANNELS)) {
        uint8_t old     = s_regs.pg0[reg];
        s_regs.pg0[reg] = val;
        output_ctrl_changed(reg - REG0_CH0_OUTPUT_CTRL, old);
      }
      else if ((reg >= REG0_CH0_INPUT_CTRL) && (reg < REG0_CH0_INPUT_CTRL + BEIJING_CHANNELS)) {
        int i            = reg - REG0_CH0_INPUT_CTRL;
        s_regs.pg0[reg]  = val;
        s_ch[i].btn_cnt  = 0;
        s_ch[i].btn_sent = 0;
      }
      else if (REG0_MODULE_CTRL == reg) {
        s_regs.pg0[reg] = val;
        for (int i = 0; i < BEIJING_CHANNELS; i++) {
          if (is_input(i)) {
            input_pull_set(i);
          }
        }
      }
      else if (REG0_STREAM_TIMING == reg) {
        s_regs.pg0[reg]  = val;
        s_stream_seconds = 0;
      }
      else if (REG0_TRANSPORT == reg) {
        if (val > BEIJING_TRANSPORT_WIFI) {
          return VSCP_ERROR_PARAMETER;
        }
        s_regs.pg0[reg] = val; // Used after the next restart
      }
      else if (reg < REG0_COUNT) {
        s_regs.pg0[reg] = val; // Subzones, debounce, short pulse
      }
      else {
        return VSCP_ERROR_INDEX_OOB;
      }
      break;

    case 1:
      if (reg >= REG1_COUNT) {
        return VSCP_ERROR_INDEX_OOB;
      }
      s_regs.pg1[reg] = val;
      if (reg < REG1_CH0_PROTECT_TIME) {
        // New pulse time: do not wait out a longer old one
        int i = reg / 2;
        if (s_ch[i].pulse_active && (s_ch[i].pulse_timer > pulse_time(i))) {
          s_ch[i].pulse_timer = pulse_time(i);
        }
      }
      else {
        // New protection time: restart the timer of an output that is on
        int i = (reg - REG1_CH0_PROTECT_TIME) / 2;
        if (!is_input(i) && s_ch[i].out) {
          protect_reload(i);
        }
      }
      break;

    case BEIJING_DM_PAGE:
      if (reg >= sizeof(s_regs.dm)) {
        return VSCP_ERROR_INDEX_OOB;
      }
      s_regs.dm[reg] = val;
      break;

    default:
      return VSCP_ERROR_INDEX_OOB;
  }
  regs_changed();
  return VSCP_ERROR_SUCCESS;
}

// The firmware keeps the user id and nickname in its context; save them
static int
cb_stdreg_change(vscp_frmw2_firmware_context_t *pctx, uint32_t stdreg)
{
  if (VSCP_STD_REGISTER_USER_ID == stdreg) {
    memcpy(s_regs.user_id, pctx->userId, sizeof(s_regs.user_id));
    regs_changed();
  }
  else if ((VSCP_STD_REGISTER_NICKNAME_ID_LSB == stdreg) || (VSCP_STD_REGISTER_NICKNAME_ID_MSB == stdreg)) {
    s_regs.nickname = pctx->nickname;
    regs_changed();
  }
  return VSCP_ERROR_SUCCESS;
}

static int
cb_restore_defaults(vscp_frmw2_firmware_context_t *pctx)
{
  ESP_LOGI(TAG, "Restoring the defaults");
  regs_defaults(); // Keeps nickname and transport
  pctx->zone    = s_regs.pg0[REG0_ZONE];
  pctx->subzone = s_regs.pg0[REG0_SUBZONE];
  memcpy(pctx->userId, s_regs.user_id, sizeof(pctx->userId));
  s_stream_seconds = 0;
  channels_init();
  regs_changed();
  return VSCP_ERROR_SUCCESS;
}

static void
cb_enter_bootloader(vscp_frmw2_firmware_context_t *pctx)
{
  // No VSCP bootloader. Firmware is updated over USB/serial (idf.py flash).
}

static void
cb_reset(vscp_frmw2_firmware_context_t *pctx)
{
  vscp_core_request_restart();
}

static void
cb_feed_watchdog(vscp_frmw2_firmware_context_t *pctx)
{
  vTaskDelay(1); // Long waits in the firmware (drop nickname delay) must not starve the idle task
}

static const vscp_frmw2_ops_t s_fw_ops = {
  .get_milliseconds          = cb_get_milliseconds,
  .get_timestamp             = cb_get_timestamp,
  .send_event                = cb_send_event,
  .dm_action                 = cb_dm_action,
  .segment_ctrl_heartbeat    = cb_segment_ctrl_heartbeat,
  .report_events_of_interest = cb_report_events_of_interest,
  .set_event_time            = cb_set_event_time,
  .get_ip_addr               = cb_get_ip_addr,
  .read_reg                  = cb_read_reg,
  .write_reg                 = cb_write_reg,
  .stdreg_change             = cb_stdreg_change,
  .restore_defaults          = cb_restore_defaults,
  .enter_bootloader          = cb_enter_bootloader,
  .reset                     = cb_reset,
  .feed_watchdog             = cb_feed_watchdog,
};

// ****************************************************************************
//                                 Core task
// ****************************************************************************

static void
core_task(void *arg)
{
  uint32_t ip          = 0;
  uint32_t last_second = millis();

  for (;;) {
    // IP address for the capabilities event: IPv4 in the first four bytes,
    // MSB first, the rest zero (as the VSCP daemon does)
    if (ip != s_ip_addr) {
      ip = s_ip_addr;
      memset(s_fw.ipaddr, 0, sizeof(s_fw.ipaddr));
      memcpy(s_fw.ipaddr, (const void *) &ip, 4); // Network byte order is MSB first
    }

    vscp_event_t *pev = NULL;
    if (pdTRUE == xQueueReceive(s_queue, &pev, pdMS_TO_TICKS(CORE_LOOP_MS))) {
      // Protocol events (register read/write, ...), nickname discovery and the decision matrix
      vscp_frmw2_work(&s_fw, pev);
      vscp_fwhlp_deleteEvent(&pev);
    }
    else {
      vscp_frmw2_work(&s_fw, NULL); // Nickname discovery timing, heartbeat and capabilities
    }

    // The firmware can change the nickname without telling (drop nickname)
    if ((BEIJING_TRANSPORT_CAN == s_transport) && (s_fw.nickname != s_regs.nickname)) {
      s_regs.nickname = s_fw.nickname;
      regs_changed();
    }
    // On Wi-Fi a dropped nickname is never found again: take the saved or
    // configured one back, so CLASS1.PROTOCOL register access keeps working
    if ((BEIJING_TRANSPORT_WIFI == s_transport) && (NICKNAME_FREE == s_fw.nickname)) {
      regs_to_context();
    }

    short_done_work();
    inputs_work();
    led_work(button_work());

    if ((millis() - last_second) >= 1000) {
      last_second += 1000;
      one_second_work();
    }

    // * * * Save changed registers * * *
    if (s_save_pending && ((millis() - s_save_time) >= BEIJING_SAVE_DELAY_MS)) {
      regs_save();
    }

    if (s_restart_requested) {
      if (s_save_pending) {
        regs_save();
      }
      ESP_LOGI(TAG, "Restarting");
      vTaskDelay(pdMS_TO_TICKS(200)); // Let replies go out
      esp_restart();
    }
  }
}

int
vscp_core_init(void)
{
  regs_load();
  s_transport =
    (BEIJING_TRANSPORT_WIFI == s_regs.pg0[REG0_TRANSPORT]) ? BEIJING_TRANSPORT_WIFI : BEIJING_TRANSPORT_CAN;
  return s_transport;
}

void
vscp_core_start(const uint8_t *guid)
{
  // Status LED
#if CONFIG_BEIJING_STATUS_LED_GPIO >= 0
  gpio_reset_pin(CONFIG_BEIJING_STATUS_LED_GPIO);
  gpio_set_direction(CONFIG_BEIJING_STATUS_LED_GPIO, GPIO_MODE_OUTPUT);
  led_set(0);
#endif

  // Init button (pressed = low)
  gpio_reset_pin(CONFIG_BEIJING_INIT_BUTTON_GPIO);
  gpio_set_direction(CONFIG_BEIJING_INIT_BUTTON_GPIO, GPIO_MODE_INPUT);
  gpio_set_pull_mode(CONFIG_BEIJING_INIT_BUTTON_GPIO, GPIO_PULLUP_ONLY);

  // VSCP firmware: Level I on CAN, Level II on Wi-Fi
  memset(&s_fw, 0, sizeof(s_fw));
  s_fw.level                      = (BEIJING_TRANSPORT_CAN == s_transport) ? VSCP_LEVEL1 : VSCP_LEVEL2;
  s_fw.state                      = FRMW2_STATE_NONE;
  s_fw.probe_timeout              = VSCP_FRMW2_UNASSIGNED;
  s_fw.probe_timeout_count        = VSCP_FRMW2_UNASSIGNED;
  s_fw.bEnableErrorReporting      = 1;
  s_fw.bInterestedInAllEvents     = 1;
  s_fw.bDmLevel1Rows              = 1; // Level I (8 byte) decision matrix rows, as in the MDF
  s_fw.interval_heartbeat         = 60000;
  s_fw.interval_caps              = 60000;
  s_fw.pDm                        = s_regs.dm;
  s_fw.nDmRows                    = BEIJING_DM_ROWS;
  s_fw.sizeDmRow                  = BEIJING_DM_ROW_SIZE;
  s_fw.regOffsetDm                = BEIJING_DM_OFFSET;
  s_fw.pageDm                     = BEIJING_DM_PAGE;
  s_fw.high_end_srv_port          = 9598;
  s_fw.vscp_major_version         = 1;
  s_fw.vscp_minor_version         = 6;
  s_fw.manufacturerId             = 0;
  s_fw.manufacturerSubId          = 0;
  s_fw.firmware_major_version     = THIS_FIRMWARE_MAJOR_VERSION;
  s_fw.firmware_minor_version     = THIS_FIRMWARE_MINOR_VERSION;
  s_fw.firmware_sub_minor_version = THIS_FIRMWARE_RELEASE_VERSION;
  s_fw.bootloader_algorithm       = VSCP_BOOTLOADER_NONE15; // No bootloader (0xff)
  s_fw.standard_device_family     = 0;
  s_fw.standard_device_type       = 0;
  s_fw.firmware_device_code       = 0;
  memcpy(s_fw.guid, guid, 16);
  // Up to 32 characters, zero filled (not terminated when it is 32 long)
  memcpy(s_fw.mdfurl, CONFIG_BEIJING_MDF_URL, strnlen(CONFIG_BEIJING_MDF_URL, sizeof(s_fw.mdfurl)));
  strncpy((char *) s_fw.deviceName, THIS_FIRMWARE_DEVICE_NAME, sizeof(s_fw.deviceName) - 1);
  s_fw.ops = &s_fw_ops;
  regs_to_context();

  // I/O channels (after the firmware context: pulse_start may try to send events)
  channels_init();

  crcInit(); // Frame CRCs (UDP/multicast)

  s_queue = xQueueCreate(CORE_QUEUE_SIZE, sizeof(vscp_event_t *));
  if (VSCP_ERROR_SUCCESS != vscp_frmw2_init(&s_fw)) {
    ESP_LOGE(TAG, "Failed to start the VSCP firmware");
  }
  ESP_LOGI(TAG,
           "VSCP %s node, nickname 0x%04x",
           (BEIJING_TRANSPORT_CAN == s_transport) ? "Level I (CAN)" : "Level II (Wi-Fi)",
           s_fw.nickname);
  xTaskCreate(core_task, "vscp-core", CORE_TASK_STACK, NULL, CORE_TASK_PRIORITY, NULL);
}
