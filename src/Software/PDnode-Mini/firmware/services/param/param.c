/**
 * @file    param.c
 * @brief   Global parameter registry: look-up, access checks and text
 *          conversion.
 */

#include "param.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief  Number of parameters in the table.
 * @param  None
 * @return Parameter count.
 */
size_t param_count(void)
{
  return g_param_table_count;
}

/**
 * @brief  Parameter at a table position. The table is sorted by identifier.
 * @param  position  0..param_count()-1.
 * @return Description, or NULL.
 */
const param_desc_t *param_at(size_t position)
{
  return (position < g_param_table_count) ? &g_param_table[position] : NULL;
}

/**
 * @brief  Find a parameter by identifier.
 * @param  id  Identifier.
 * @return Description, or NULL.
 */
const param_desc_t *param_by_id(uint16_t id)
{
  size_t low = 0U;
  size_t high = g_param_table_count;

  /* Binary search; the table is sorted by identifier. */
  while (low < high)
  {
    size_t mid = low + ((high - low) / 2U);

    if (g_param_table[mid].id == id)
    {
      return &g_param_table[mid];
    }
    if (g_param_table[mid].id < id)
    {
      low = mid + 1U;
    }
    else
    {
      high = mid;
    }
  }
  return NULL;
}

/**
 * @brief  Find a parameter by name. An instance number may be appended
 *         ("pd.enable.2").
 * @param  name      Name, terminated.
 * @param  instance  Receives the instance number, 0 when none was given.
 * @return Description, or NULL.
 */
const param_desc_t *param_by_name(const char *name, uint8_t *instance)
{
  size_t length;
  const char *dot;
  uint8_t number = 0U;

  if (name == NULL)
  {
    return NULL;
  }
  length = strlen(name);

  /* A trailing ".<number>" is the instance. */
  dot = strrchr(name, '.');
  if ((dot != NULL) && (dot[1] >= '0') && (dot[1] <= '9'))
  {
    char *end;
    unsigned long parsed = strtoul(&dot[1], &end, 10);

    if ((*end == '\0') && (parsed <= 255UL))
    {
      number = (uint8_t)parsed;
      length = (size_t)(dot - name);
    }
  }
  if (instance != NULL)
  {
    *instance = number;
  }
  for (size_t i = 0U; i < g_param_table_count; i++)
  {
    if ((strlen(g_param_table[i].name) == length) && (strncmp(g_param_table[i].name, name, length) == 0))
    {
      return &g_param_table[i];
    }
  }
  return NULL;
}

/**
 * @brief  First and last valid instance of a parameter.
 * @param  desc   Parameter.
 * @param  first  Receives the first instance (0 or 1).
 * @param  last   Receives the last instance.
 * @return None
 */
void param_instances(const param_desc_t *desc, uint8_t *first, uint8_t *last)
{
  uint8_t count = (desc != NULL) ? desc->count : 0U;

  if (first != NULL)
  {
    *first = (count == 0U) ? 0U : 1U;
  }
  if (last != NULL)
  {
    *last = count;
  }
}

/**
 * @brief  Check an instance number against a parameter.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @return true when the instance exists.
 */
static bool instance_ok(const param_desc_t *desc, uint8_t instance)
{
  return (desc->count == 0U) ? (instance == 0U) : ((instance >= 1U) && (instance <= desc->count));
}

/**
 * @brief  Read a parameter.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @param  value     Receives the value.
 * @return ::PARAM_OK or an error code.
 */
param_status_t param_get(const param_desc_t *desc, uint8_t instance, param_value_t *value)
{
  if ((desc == NULL) || (value == NULL))
  {
    return PARAM_ERR_UNKNOWN;
  }
  if (!instance_ok(desc, instance))
  {
    return PARAM_ERR_INSTANCE;
  }
  if ((desc->flags & PARAM_FLAG_READ) == 0U)
  {
    return PARAM_ERR_ACCESS;
  }
  (void)memset(value, 0, sizeof(*value));
  return param_table_read(desc, instance, value);
}

/**
 * @brief  Write a parameter. Range and access are checked here.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @param  value     New value.
 * @return ::PARAM_OK or an error code.
 */
param_status_t param_set(const param_desc_t *desc, uint8_t instance, const param_value_t *value)
{
  param_value_t checked;

  if ((desc == NULL) || (value == NULL))
  {
    return PARAM_ERR_UNKNOWN;
  }
  if (!instance_ok(desc, instance))
  {
    return PARAM_ERR_INSTANCE;
  }
  if ((desc->flags & PARAM_FLAG_WRITE) == 0U)
  {
    return PARAM_ERR_ACCESS;
  }

  checked = *value;
  switch ((param_type_t)desc->type)
  {
    case PARAM_TYPE_BOOL:
      if (checked.u32 > 1U)
      {
        return PARAM_ERR_VALUE;
      }
      break;

    case PARAM_TYPE_U32:
      if ((checked.u32 > (uint32_t)INT32_MAX) || ((int32_t)checked.u32 < desc->min) ||
          ((int32_t)checked.u32 > desc->max))
      {
        return PARAM_ERR_VALUE;
      }
      break;

    case PARAM_TYPE_I32:
      if ((checked.i32 < desc->min) || (checked.i32 > desc->max))
      {
        return PARAM_ERR_VALUE;
      }
      break;

    case PARAM_TYPE_STRING:
    {
      size_t length;

      /* Terminated, printable ASCII, not longer than the parameter allows. */
      checked.str[sizeof(checked.str) - 1U] = '\0';
      length = strlen(checked.str);
      if (((int32_t)length < desc->min) || ((int32_t)length > desc->max))
      {
        return PARAM_ERR_VALUE;
      }
      for (size_t i = 0U; i < length; i++)
      {
        if ((checked.str[i] < 0x20) || (checked.str[i] > 0x7E) || (checked.str[i] == '"') || (checked.str[i] == '\\'))
        {
          return PARAM_ERR_VALUE;
        }
      }
      break;
    }

    case PARAM_TYPE_IP4:
    default:
      break;
  }
  return param_table_write(desc, instance, &checked);
}

/**
 * @brief  Convert a value to text.
 * @param  desc   Parameter the value belongs to.
 * @param  value  Value.
 * @param  text   Receives the text.
 * @param  size   Size of the buffer.
 * @return None
 */
void param_value_to_text(const param_desc_t *desc, const param_value_t *value, char *text, size_t size)
{
  if ((desc == NULL) || (value == NULL) || (text == NULL) || (size == 0U))
  {
    return;
  }
  switch ((param_type_t)desc->type)
  {
    case PARAM_TYPE_BOOL:
    case PARAM_TYPE_U32:
      (void)snprintf(text, size, "%lu", (unsigned long)value->u32);
      break;
    case PARAM_TYPE_I32:
      (void)snprintf(text, size, "%ld", (long)value->i32);
      break;
    case PARAM_TYPE_IP4:
      (void)snprintf(text, size, "%u.%u.%u.%u", (unsigned)value->ip[0], (unsigned)value->ip[1],
                     (unsigned)value->ip[2], (unsigned)value->ip[3]);
      break;
    case PARAM_TYPE_STRING:
    default:
      (void)snprintf(text, size, "%s", value->str);
      break;
  }
}

/**
 * @brief  Read a parameter as text.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @param  text      Receives the text.
 * @param  size      Size of the buffer.
 * @return ::PARAM_OK or an error code.
 */
param_status_t param_get_text(const param_desc_t *desc, uint8_t instance, char *text, size_t size)
{
  param_value_t value;
  param_status_t status = param_get(desc, instance, &value);

  if (status == PARAM_OK)
  {
    param_value_to_text(desc, &value, text, size);
  }
  return status;
}

/**
 * @brief  Write a parameter from text.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @param  text      Value as text, terminated.
 * @return ::PARAM_OK or an error code.
 */
param_status_t param_set_text(const param_desc_t *desc, uint8_t instance, const char *text)
{
  param_value_t value;
  char *end = NULL;

  if ((desc == NULL) || (text == NULL))
  {
    return PARAM_ERR_UNKNOWN;
  }
  (void)memset(&value, 0, sizeof(value));

  switch ((param_type_t)desc->type)
  {
    case PARAM_TYPE_BOOL:
      if ((strcmp(text, "1") == 0) || (strcmp(text, "on") == 0) || (strcmp(text, "true") == 0))
      {
        value.u32 = 1U;
      }
      else if ((strcmp(text, "0") == 0) || (strcmp(text, "off") == 0) || (strcmp(text, "false") == 0))
      {
        value.u32 = 0U;
      }
      else
      {
        return PARAM_ERR_VALUE;
      }
      break;

    case PARAM_TYPE_U32:
      if ((text[0] < '0') || (text[0] > '9'))
      {
        return PARAM_ERR_VALUE;
      }
      value.u32 = (uint32_t)strtoul(text, &end, 0);
      if (*end != '\0')
      {
        return PARAM_ERR_VALUE;
      }
      break;

    case PARAM_TYPE_I32:
      value.i32 = (int32_t)strtol(text, &end, 0);
      if ((end == text) || (*end != '\0'))
      {
        return PARAM_ERR_VALUE;
      }
      break;

    case PARAM_TYPE_IP4:
    {
      const char *cursor = text;

      for (uint32_t i = 0U; i < 4U; i++)
      {
        unsigned long octet;

        if ((*cursor < '0') || (*cursor > '9'))
        {
          return PARAM_ERR_VALUE;
        }
        octet = strtoul(cursor, &end, 10);
        if ((octet > 255UL) || (*end != ((i < 3U) ? '.' : '\0')))
        {
          return PARAM_ERR_VALUE;
        }
        value.ip[i] = (uint8_t)octet;
        cursor = end + 1;
      }
      break;
    }

    case PARAM_TYPE_STRING:
    default:
      if (strlen(text) >= sizeof(value.str))
      {
        return PARAM_ERR_VALUE;
      }
      (void)strcpy(value.str, text);
      break;
  }
  return param_set(desc, instance, &value);
}

/**
 * @brief  Text for a status code.
 * @param  status  Status code.
 * @return Constant string.
 */
const char *param_status_text(param_status_t status)
{
  static const char *const text[] = {
    "ok", "unknown parameter", "no such instance", "access denied", "invalid value", "operation failed",
    "not available",
  };

  return ((size_t)status < (sizeof(text) / sizeof(text[0]))) ? text[status] : "error";
}
