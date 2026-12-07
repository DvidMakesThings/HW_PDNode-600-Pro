/**
 * @file    bsp_xspi.c
 * @brief   Board support: command transport on XSPI1 (external serial flash).
 */

#include "bsp_xspi.h"

#include <stddef.h>

#include "CONFIG.h"
#include "mx_hal_def.h"

/**
 * @brief  Fill the HAL command structure and start the command.
 * @param  command    Command description.
 * @param  data_len   Length of the data phase in bytes, 0 = no data phase.
 * @return true when the command phase was accepted.
 */
static bool send_command(const bsp_xspi_command_t *command, size_t data_len)
{
  hal_xspi_regular_cmd_t cmd = { 0 };

  cmd.operation_type                  = HAL_XSPI_OPERATION_COMMON_CFG;
  cmd.io_select                       = HAL_XSPI_IO_3_0;
  cmd.instruction                     = command->instruction;
  cmd.instruction_mode                = HAL_XSPI_INSTRUCTION_1LINE;
  cmd.instruction_width               = HAL_XSPI_INSTRUCTION_8BIT;
  cmd.instruction_dtr_mode_status     = HAL_XSPI_INSTRUCTION_DTR_DISABLED;
  cmd.addr                            = command->address;
  cmd.addr_mode                       = command->has_address ? HAL_XSPI_ADDR_1LINE : HAL_XSPI_ADDR_NONE;
  cmd.addr_width                      = HAL_XSPI_ADDR_24BIT;
  cmd.addr_dtr_mode_status            = HAL_XSPI_ADDR_DTR_DISABLED;
  cmd.alternate_bytes_mode            = HAL_XSPI_ALTERNATE_BYTES_NONE;
  cmd.alternate_bytes_width           = HAL_XSPI_ALTERNATE_BYTES_8BIT;
  cmd.alternate_bytes_dtr_mode_status = HAL_XSPI_ALTERNATE_BYTES_DTR_DISABLED;
  cmd.data_dtr_mode_status            = HAL_XSPI_DATA_DTR_DISABLED;
  cmd.dummy_cycle                     = command->dummy_cycles;
  cmd.dqs_mode_status                 = HAL_XSPI_DQS_DISABLED;
  cmd.size_byte                       = (uint32_t)data_len;

  if (data_len == 0U)
  {
    cmd.data_mode = HAL_XSPI_REGULAR_DATA_NONE;
  }
  else if (command->data_lines == 4U)
  {
    cmd.data_mode = HAL_XSPI_REGULAR_DATA_4LINES;
  }
  else
  {
    cmd.data_mode = HAL_XSPI_REGULAR_DATA_1LINE;
  }

  return HAL_XSPI_SendRegularCmd(mx_xspi1_gethandle(), &cmd, CFG_XSPI_TIMEOUT_MS) == HAL_OK;
}

/**
 * @brief  Send a command without data phase.
 * @param  command  Command description.
 * @return true on success.
 */
bool bsp_xspi_command(const bsp_xspi_command_t *command)
{
  return (command != NULL) && send_command(command, 0U);
}

/**
 * @brief  Send a command and read its data phase.
 * @param  command  Command description.
 * @param  data     Receives the data.
 * @param  len      Number of bytes to read, at least 1.
 * @return true on success.
 */
bool bsp_xspi_read(const bsp_xspi_command_t *command, uint8_t *data, size_t len)
{
  if ((command == NULL) || (data == NULL) || (len == 0U))
  {
    return false;
  }
  return send_command(command, len) &&
         (HAL_XSPI_Receive(mx_xspi1_gethandle(), data, CFG_XSPI_TIMEOUT_MS) == HAL_OK);
}

/**
 * @brief  Send a command and write its data phase.
 * @param  command  Command description.
 * @param  data     Data to write.
 * @param  len      Number of bytes to write, at least 1.
 * @return true on success.
 */
bool bsp_xspi_write(const bsp_xspi_command_t *command, const uint8_t *data, size_t len)
{
  if ((command == NULL) || (data == NULL) || (len == 0U))
  {
    return false;
  }
  return send_command(command, len) &&
         (HAL_XSPI_Transmit(mx_xspi1_gethandle(), data, CFG_XSPI_TIMEOUT_MS) == HAL_OK);
}
