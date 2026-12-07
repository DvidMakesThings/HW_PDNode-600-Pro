/**
 * @file    can_proto.c
 * @brief   CAN interface: parameter access and status broadcast.
 */

#include "can_proto.h"

#include <stddef.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_can.h"
#include "bsp_system.h"
#include "can_bus.h"
#include "fw_update.h"
#include "health.h"
#include "param.h"
#include "param_table.h"
#include "pd_ports.h"
#include "settings.h"
#include "FreeRTOS.h"
#include "task.h"

/** Longest wait for a frame, so that supervision and broadcast stay on time. */
#define CAN_PROTO_POLL_MS  100U
/** Payload of a Classic CAN frame and of the largest CAN FD frame. */
#define CLASSIC_LEN        8U
#define FD_LEN             64U
/** Status broadcast: value sent for a supply voltage that is not available. */
#define STATUS_NO_VOLTAGE  0xFFFFU
/** Status broadcast: value sent for a supply current that is not available. */
#define STATUS_NO_CURRENT  INT16_MIN

/** Text being collected by SET_TEXT. */
static char s_text[CFG_PARAM_STR_MAX];
static size_t s_text_len;
static uint16_t s_text_id;
static uint8_t s_text_instance;

/** Firmware transfer: data collected until a block can be written. */
static uint8_t s_fw_buffer[CFG_CAN_FW_BLOCK_BYTES];
static size_t s_fw_fill;
/** Firmware transfer: true between a successful BEGIN and END/ABORT/error. */
static bool s_fw_active;
/** true = transmitted CAN FD frames use bit-rate switching (setting can.tx_brs). */
static bool s_tx_brs;
/** Firmware transfer: sequence number expected in the next DATA frame. */
static uint8_t s_fw_sequence;
/** Firmware transfer: bytes accepted so far. */
static uint32_t s_fw_received;
/** Firmware transfer: time of the last frame, for the time-out. */
static uint32_t s_fw_last_ms;

/**
 * @brief  Round a payload length up to a valid CAN FD length.
 * @param  len  Number of payload bytes, 0..64.
 * @return Valid frame length.
 */
static uint8_t fd_length(size_t len)
{
  static const uint8_t steps[] = { 12U, 16U, 20U, 24U, 32U, 48U, 64U };

  if (len <= 8U)
  {
    return (uint8_t)len;
  }
  for (size_t i = 0U; i < sizeof(steps); i++)
  {
    if (len <= steps[i])
    {
      return steps[i];
    }
  }
  return 64U;
}

/**
 * @brief  Send a frame in the configured transmit format.
 * @param  id       11-bit identifier.
 * @param  data     Payload.
 * @param  len      Number of payload bytes.
 * @param  tx_fd    true = CAN FD frame; bit-rate switching follows the
 *                  setting can.tx_brs.
 * @return None
 */
static void send(uint32_t id, const uint8_t *data, size_t len, bool tx_fd)
{
  bsp_can_frame_t frame;

  (void)memset(&frame, 0, sizeof(frame));
  frame.id = id;
  frame.fd = tx_fd;
  frame.brs = tx_fd && s_tx_brs;
  frame.len = tx_fd ? fd_length(len) : (uint8_t)((len > CLASSIC_LEN) ? CLASSIC_LEN : len);
  (void)memcpy(frame.data, data, (len > frame.len) ? frame.len : len);
  (void)bsp_can_send(&frame);
}

/**
 * @brief  Hand the collected firmware data to the update service.
 * @param  None
 * @return Result of the update service.
 */
static fw_result_t fw_flush(void)
{
  fw_result_t result = FW_OK;

  if (s_fw_fill > 0U)
  {
    result = fw_update_write(s_fw_buffer, (uint32_t)s_fw_fill);
    s_fw_fill = 0U;
  }
  return result;
}

/**
 * @brief  Execute a firmware transfer request and send the response. The
 *         image goes through the same update service as a web upload or a
 *         USB stick; nothing is written to the MCU flash here.
 * @param  request  Received frame, at least 4 bytes.
 * @param  node_id  Node address of this device.
 * @param  tx_fd    Transmit format of the response.
 * @return None
 */
static void handle_fw(const bsp_can_frame_t *request, uint8_t node_id, bool tx_fd)
{
  uint8_t response[8] = { 0U };
  fw_result_t result = FW_OK;
  uint32_t size = 0U;
  size_t len;

  s_fw_last_ms = bsp_millis();
  switch (request->data[0])
  {
    case CAN_PROTO_CMD_FW_BEGIN:
      if (request->len < 8U)
      {
        result = FW_ERR_PARAM;
        break;
      }
      if (s_fw_active)
      {
        /* A new BEGIN restarts a transfer of this interface. */
        fw_update_abort();
      }
      (void)memcpy(&size, &request->data[4], sizeof(size));
      result = fw_update_begin(size);
      s_fw_active = (result == FW_OK);
      s_fw_sequence = 0U;
      s_fw_received = 0U;
      s_fw_fill = 0U;
      break;

    case CAN_PROTO_CMD_FW_DATA:
      len = request->data[2];
      if (!s_fw_active)
      {
        result = FW_ERR_SEQUENCE;
      }
      else if ((len == 0U) || (len > ((size_t)request->len - 3U)))
      {
        result = FW_ERR_PARAM;
      }
      else if (request->data[1] != s_fw_sequence)
      {
        /* Lost or repeated frame: nothing is taken, the response tells the
           sender which frame is expected. */
        result = FW_ERR_SEQUENCE;
      }
      else
      {
        for (size_t i = 0U; (i < len) && (result == FW_OK); i++)
        {
          s_fw_buffer[s_fw_fill] = request->data[3U + i];
          s_fw_fill++;
          if (s_fw_fill == sizeof(s_fw_buffer))
          {
            result = fw_flush();
          }
        }
        if (result == FW_OK)
        {
          s_fw_sequence++;
          s_fw_received += (uint32_t)len;
        }
        else
        {
          /* The update service has ended the reception. */
          s_fw_active = false;
        }
      }
      break;

    case CAN_PROTO_CMD_FW_END:
      if (!s_fw_active)
      {
        result = FW_ERR_SEQUENCE;
      }
      else
      {
        result = fw_flush();
        if (result == FW_OK)
        {
          result = fw_update_finish();
        }
        s_fw_active = false;
      }
      break;

    default: /* CAN_PROTO_CMD_FW_ABORT */
      if (s_fw_active)
      {
        fw_update_abort();
        s_fw_active = false;
      }
      break;
  }

  response[0] = request->data[0] | CAN_PROTO_RESPONSE_FLAG;
  response[1] = (uint8_t)result;
  response[2] = s_fw_sequence;
  (void)memcpy(&response[4], &s_fw_received, sizeof(s_fw_received));
  send(CFG_CAN_ID_RESPONSE_BASE + node_id, response, sizeof(response), tx_fd);
}

/**
 * @brief  Execute a request and send the response.
 * @param  request  Received frame.
 * @param  node_id  Node address of this device.
 * @param  tx_fd    Transmit format of the response.
 * @return None
 */
static void handle_request(const bsp_can_frame_t *request, uint8_t node_id, bool tx_fd)
{
  uint8_t response[FD_LEN];
  size_t response_len = 4U;
  param_status_t status = PARAM_ERR_UNKNOWN;
  const param_desc_t *desc;
  param_value_t value;
  uint8_t command;
  uint8_t instance;
  /* Characters per frame depend on the format the frame travels in. */
  size_t get_chunk = tx_fd ? (FD_LEN - 4U) : (CLASSIC_LEN - 4U);
  size_t set_chunk = request->fd ? (FD_LEN - 5U) : (CLASSIC_LEN - 5U);

  if (request->len < 4U)
  {
    return;
  }
  command = request->data[0];
  if ((command >= CAN_PROTO_CMD_FW_BEGIN) && (command <= CAN_PROTO_CMD_FW_ABORT))
  {
    handle_fw(request, node_id, tx_fd);
    return;
  }
  instance = request->data[3];
  desc = param_by_id(PARAM_ID(request->data[1], request->data[2]));
  (void)memset(response, 0, sizeof(response));
  (void)memset(&value, 0, sizeof(value));

  if (desc == NULL)
  {
    status = PARAM_ERR_UNKNOWN;
  }
  else if (command == CAN_PROTO_CMD_GET)
  {
    status = (desc->type == PARAM_TYPE_STRING) ? PARAM_ERR_VALUE : param_get(desc, instance, &value);
    if (status == PARAM_OK)
    {
      /* u32, i32 and ip share the storage; the MCU is little endian. */
      (void)memcpy(&response[4], &value, 4U);
      response_len = 8U;
    }
  }
  else if (command == CAN_PROTO_CMD_SET)
  {
    if ((request->len < 8U) || (desc->type == PARAM_TYPE_STRING))
    {
      status = PARAM_ERR_VALUE;
    }
    else
    {
      (void)memcpy(&value, &request->data[4], 4U);
      status = param_set(desc, instance, &value);
    }
  }
  else if (command == CAN_PROTO_CMD_GET_TEXT)
  {
    char text[CFG_PARAM_STR_MAX];
    size_t offset = (request->len > 4U) ? request->data[4] : 0U;

    status = param_get_text(desc, instance, text, sizeof(text));
    if (status == PARAM_OK)
    {
      size_t length = strlen(text);
      size_t count = (offset < length) ? (length - offset) : 0U;

      if (count > get_chunk)
      {
        count = get_chunk;
      }
      (void)memcpy(&response[4], &text[(offset < length) ? offset : length], count);
      response_len = 4U + count;
    }
  }
  else if (command == CAN_PROTO_CMD_SET_TEXT)
  {
    size_t offset = (request->len > 4U) ? request->data[4] : 0U;
    size_t count = (request->len > 5U) ? ((size_t)request->len - 5U) : 0U;

    /* In a CAN FD frame the payload is padded; the text ends at the first
       zero byte. */
    count = strnlen((const char *)&request->data[5], count);

    if (offset == 0U)
    {
      s_text_len = 0U;
      s_text_id = desc->id;
      s_text_instance = instance;
    }
    if ((desc->type != PARAM_TYPE_STRING) || (desc->id != s_text_id) || (instance != s_text_instance) ||
        (offset != s_text_len) || ((s_text_len + count) >= sizeof(s_text)))
    {
      status = PARAM_ERR_VALUE;
      s_text_len = 0U;
      s_text_id = 0U;
    }
    else
    {
      (void)memcpy(&s_text[s_text_len], &request->data[5], count);
      s_text_len += count;
      status = PARAM_OK;
      if (count < set_chunk)
      {
        s_text[s_text_len] = '\0';
        status = param_set_text(desc, instance, s_text);
        s_text_len = 0U;
        s_text_id = 0U;
      }
    }
  }
  else
  {
    status = PARAM_ERR_ACCESS;
  }

  response[0] = (uint8_t)(command | CAN_PROTO_RESPONSE_FLAG);
  response[1] = (uint8_t)status;
  response[2] = request->data[1];
  response[3] = request->data[2];
  send(CFG_CAN_ID_RESPONSE_BASE + node_id, response, response_len, tx_fd);
}

/**
 * @brief  Send the status broadcast: health flags (lower 16 bits), supply
 *         voltage and current, enable and attach state of the USB-PD ports.
 *         A supply value that is not available is sent as the marker
 *         STATUS_NO_VOLTAGE or STATUS_NO_CURRENT, never as 0; measured values
 *         are limited so that they cannot be taken for a marker.
 * @param  node_id  Node address of this device.
 * @param  tx_fd    Transmit format.
 * @return None
 */
static void send_status(uint8_t node_id, bool tx_fd)
{
  uint8_t data[CLASSIC_LEN];
  param_value_t value;
  uint8_t enabled = 0U;
  uint8_t attached = 0U;
  uint16_t health = 0U;
  uint16_t vin = STATUS_NO_VOLTAGE;
  int16_t current = STATUS_NO_CURRENT;

  if (param_get(param_by_id(PARAM_ID_SYS_HEALTH), 0U, &value) == PARAM_OK)
  {
    health = (uint16_t)(value.u32 & 0xFFFFU);
  }
  if (param_get(param_by_id(PARAM_ID_IN_VOLTAGE), 0U, &value) == PARAM_OK)
  {
    vin = (value.u32 >= STATUS_NO_VOLTAGE) ? (uint16_t)(STATUS_NO_VOLTAGE - 1U) : (uint16_t)value.u32;
  }
  if (param_get(param_by_id(PARAM_ID_IN_CURRENT), 0U, &value) == PARAM_OK)
  {
    current = (value.i32 > INT16_MAX) ? INT16_MAX
              : ((value.i32 <= STATUS_NO_CURRENT) ? (int16_t)(STATUS_NO_CURRENT + 1) : (int16_t)value.i32);
  }
  for (uint8_t port = 1U; port <= pd_ports_count(); port++)
  {
    pd_port_info_t info;

    if (pd_ports_get(port, &info))
    {
      enabled |= info.enabled ? (uint8_t)(1U << (port - 1U)) : 0U;
      attached |= (info.comm_ok && info.status.attached) ? (uint8_t)(1U << (port - 1U)) : 0U;
    }
  }

  data[0] = (uint8_t)(health & 0xFFU);
  data[1] = (uint8_t)(health >> 8);
  data[2] = (uint8_t)(vin & 0xFFU);
  data[3] = (uint8_t)(vin >> 8);
  data[4] = (uint8_t)((uint16_t)current & 0xFFU);
  data[5] = (uint8_t)((uint16_t)current >> 8);
  data[6] = enabled;
  data[7] = attached;
  send(CFG_CAN_ID_STATUS_BASE + node_id, data, sizeof(data), tx_fd);
}

/**
 * @brief  Task function of the CAN interface. Never returns.
 * @param  argument  Not used.
 * @return None
 */
void can_proto_task(void *argument)
{
  uint32_t last_status = bsp_millis();

  (void)argument;
  health_task_register("can", true);
  (void)can_bus_start();

  for (;;)
  {
    bsp_can_frame_t frame;
    const settings_t *settings;
    uint8_t node_id;
    uint16_t status_period_ms;
    bool tx_fd;
    bool received = bsp_can_receive(&frame, CAN_PROTO_POLL_MS);

    /* Node address, format and period can be changed at any time. */
    settings = settings_lock();
    node_id = settings->can_node_id;
    status_period_ms = settings->can_status_period_ms;
    tx_fd = (settings->can_tx_fd != 0U);
    s_tx_brs = (settings->can_tx_brs != 0U);
    settings_unlock(false);

    if (received && !frame.extended && (frame.id == (CFG_CAN_ID_REQUEST_BASE + node_id)))
    {
      handle_request(&frame, node_id, tx_fd);
    }

    can_bus_supervise(NULL);
    health_task_alive();

    /* A firmware transfer that stopped must not block the other update
       sources. */
    if (s_fw_active && ((bsp_millis() - s_fw_last_ms) > CFG_CAN_FW_TIMEOUT_MS))
    {
      fw_update_abort();
      s_fw_active = false;
    }

    if ((status_period_ms != 0U) && ((bsp_millis() - last_status) >= status_period_ms))
    {
      last_status = bsp_millis();
      send_status(node_id, tx_fd);
    }
  }
}
