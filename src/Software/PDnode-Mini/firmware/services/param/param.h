/**
 * @file    param.h
 * @brief   Global parameter registry.
 *
 * Every value of the device that can be read or changed from outside is a
 * parameter in one table (param_table.c). The four interfaces - web UI
 * (HTTP/JSON), command line (USB-CDC), SNMP and CAN - contain no knowledge of
 * the device functions; they only translate their protocol to parameter
 * accesses. A parameter added to the table is available on all of them.
 *
 * Addressing
 * ----------
 * A parameter has a 16-bit identifier (group << 8 | item) and a name
 * ("group.item"). Parameters that exist once per port have instances
 * 1..count; all others use instance 0.
 *
 * | Interface | Address of instance n of parameter (group, item)            |
 * |-----------|--------------------------------------------------------------|
 * | CLI       | name, instance appended: "pd.enable.2"                       |
 * | HTTP      | same names in the JSON API                                   |
 * | SNMP      | 1.3.6.1.4.1.<enterprise>.1.<group>.<item>.<n>                |
 * | CAN       | bytes: group, item, n                                        |
 */

#ifndef PARAM_H
#define PARAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "CONFIG.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Data type of a parameter. */
typedef enum
{
  PARAM_TYPE_BOOL = 0,  /**< 0 or 1, in param_value_t::u32. */
  PARAM_TYPE_U32,       /**< Unsigned number, in param_value_t::u32. */
  PARAM_TYPE_I32,       /**< Signed number, in param_value_t::i32. */
  PARAM_TYPE_STRING,    /**< Text, in param_value_t::str. */
  PARAM_TYPE_IP4        /**< IPv4 address, in param_value_t::ip. */
} param_type_t;

#define PARAM_FLAG_READ     0x01U  /**< Can be read. */
#define PARAM_FLAG_WRITE    0x02U  /**< Can be written. */
#define PARAM_FLAG_SECRET   0x04U  /**< Not disclosed over SNMP. */
#define PARAM_FLAG_ACTION   0x08U  /**< Writing triggers an action; nothing is stored. */
#define PARAM_FLAG_NOSNMP   0x10U  /**< Not part of the SNMP MIB. */
#define PARAM_FLAG_RW       (PARAM_FLAG_READ | PARAM_FLAG_WRITE)

/** Value of a parameter. The member in use follows from the type. */
typedef union
{
  uint32_t u32;                    /**< ::PARAM_TYPE_BOOL, ::PARAM_TYPE_U32. */
  int32_t  i32;                    /**< ::PARAM_TYPE_I32. */
  uint8_t  ip[4];                  /**< ::PARAM_TYPE_IP4. */
  char     str[CFG_PARAM_STR_MAX]; /**< ::PARAM_TYPE_STRING, terminated. */
} param_value_t;

/** Result of a parameter access. */
typedef enum
{
  PARAM_OK = 0,        /**< Success. */
  PARAM_ERR_UNKNOWN,   /**< No such parameter. */
  PARAM_ERR_INSTANCE,  /**< No such instance. */
  PARAM_ERR_ACCESS,    /**< Parameter cannot be read or written. */
  PARAM_ERR_VALUE,     /**< Value out of range or malformed. */
  PARAM_ERR_FAILED,    /**< The device function reported an error. */
  PARAM_ERR_UNAVAILABLE /**< The value exists but is not available now: the source did not answer, or the
                             hardware does not provide it. Interfaces report "no value", never a number. */
} param_status_t;

/** Description of one parameter. */
typedef struct
{
  uint16_t     id;     /**< group << 8 | item. */
  const char  *name;   /**< "group.item". */
  const char  *unit;   /**< Unit of the value, "" when it has none. */
  uint8_t      type;   /**< ::param_type_t. */
  uint8_t      flags;  /**< PARAM_FLAG_x. */
  uint8_t      count;  /**< 0 = single value, otherwise number of instances. */
  int32_t      min;    /**< Smallest value accepted on write (numbers). */
  int32_t      max;    /**< Largest value accepted on write (numbers). */
} param_desc_t;

/** Group and item of a parameter identifier. */
#define PARAM_GROUP(id)   ((uint8_t)((id) >> 8))
#define PARAM_ITEM(id)    ((uint8_t)((id) & 0xFFU))
#define PARAM_ID(g, i)    ((uint16_t)(((uint16_t)(g) << 8) | (uint16_t)(i)))

/**
 * @brief  Number of parameters in the table.
 * @param  None
 * @return Parameter count.
 */
size_t param_count(void);

/**
 * @brief  Parameter at a table position. The table is sorted by identifier.
 * @param  position  0..param_count()-1.
 * @return Description, or NULL.
 */
const param_desc_t *param_at(size_t position);

/**
 * @brief  Find a parameter by identifier.
 * @param  id  Identifier.
 * @return Description, or NULL.
 */
const param_desc_t *param_by_id(uint16_t id);

/**
 * @brief  Find a parameter by name. An instance number may be appended
 *         ("pd.enable.2").
 * @param  name      Name, terminated.
 * @param  instance  Receives the instance number, 0 when none was given.
 * @return Description, or NULL.
 */
const param_desc_t *param_by_name(const char *name, uint8_t *instance);

/**
 * @brief  First and last valid instance of a parameter.
 * @param  desc   Parameter.
 * @param  first  Receives the first instance (0 or 1).
 * @param  last   Receives the last instance.
 * @return None
 */
void param_instances(const param_desc_t *desc, uint8_t *first, uint8_t *last);

/**
 * @brief  Read a parameter.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @param  value     Receives the value.
 * @return ::PARAM_OK or an error code.
 */
param_status_t param_get(const param_desc_t *desc, uint8_t instance, param_value_t *value);

/**
 * @brief  Write a parameter. Range and access are checked here.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @param  value     New value.
 * @return ::PARAM_OK or an error code.
 */
param_status_t param_set(const param_desc_t *desc, uint8_t instance, const param_value_t *value);

/**
 * @brief  Read a parameter as text.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @param  text      Receives the text.
 * @param  size      Size of the buffer.
 * @return ::PARAM_OK or an error code.
 */
param_status_t param_get_text(const param_desc_t *desc, uint8_t instance, char *text, size_t size);

/**
 * @brief  Write a parameter from text.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @param  text      Value as text, terminated.
 * @return ::PARAM_OK or an error code.
 */
param_status_t param_set_text(const param_desc_t *desc, uint8_t instance, const char *text);

/**
 * @brief  Convert a value to text.
 * @param  desc   Parameter the value belongs to.
 * @param  value  Value.
 * @param  text   Receives the text.
 * @param  size   Size of the buffer.
 * @return None
 */
void param_value_to_text(const param_desc_t *desc, const param_value_t *value, char *text, size_t size);

/**
 * @brief  Text for a status code.
 * @param  status  Status code.
 * @return Constant string.
 */
const char *param_status_text(param_status_t status);

/* -- Implemented by param_table.c ------------------------------------------ */

/** The parameter table, sorted by identifier. */
extern const param_desc_t g_param_table[];
/** Number of entries in g_param_table. */
extern const size_t g_param_table_count;

/**
 * @brief  Read a value from the device function behind a parameter.
 * @param  desc      Parameter.
 * @param  instance  Instance number, already checked.
 * @param  value     Receives the value.
 * @return ::PARAM_OK or ::PARAM_ERR_FAILED.
 */
param_status_t param_table_read(const param_desc_t *desc, uint8_t instance, param_value_t *value);

/**
 * @brief  Hand a value to the device function behind a parameter.
 * @param  desc      Parameter.
 * @param  instance  Instance number, already checked.
 * @param  value     New value, already range-checked.
 * @return ::PARAM_OK, ::PARAM_ERR_VALUE or ::PARAM_ERR_FAILED.
 */
param_status_t param_table_write(const param_desc_t *desc, uint8_t instance, const param_value_t *value);

#ifdef __cplusplus
}
#endif

#endif /* PARAM_H */
