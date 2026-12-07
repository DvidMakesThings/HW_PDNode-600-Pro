/**
 * @file    snmp_agent.c
 * @brief   SNMP agent on a UDP socket, mapping the parameter registry to a
 *          MIB.
 */

#include "snmp_agent.h"

#include <stdio.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_system.h"
#include "net.h"
#include "param.h"
#include "settings.h"
#include "FreeRTOS.h"
#include "task.h"

#include "lwip/sockets.h"

/* -- BER and SNMP constants ------------------------------------------------- */
#define BER_INTEGER        0x02U
#define BER_OCTET_STRING   0x04U
#define BER_NULL           0x05U
#define BER_OID            0x06U
#define BER_SEQUENCE       0x30U
#define SNMP_IPADDRESS     0x40U
#define SNMP_COUNTER32     0x41U
#define SNMP_GAUGE32       0x42U
#define SNMP_TIMETICKS     0x43U
#define SNMP_NO_SUCH_OBJECT    0x80U
#define SNMP_NO_SUCH_INSTANCE  0x81U
#define SNMP_END_OF_MIB_VIEW   0x82U
#define PDU_GET            0xA0U
#define PDU_GETNEXT        0xA1U
#define PDU_RESPONSE       0xA2U
#define PDU_SET            0xA3U
#define PDU_GETBULK        0xA5U

#define ERR_NONE           0
#define ERR_TOO_BIG        1
#define ERR_NO_SUCH_NAME   2
#define ERR_BAD_VALUE      3
#define ERR_GEN            5
#define ERR_WRONG_TYPE     7
#define ERR_WRONG_VALUE    10
#define ERR_NOT_WRITABLE   17
/** Internal result, never sent: the value of the object is not available now. */
#define ERR_UNAVAILABLE    100

#define OID_MAX            20U   /**< Longest object identifier handled. */
#define BULK_REPEATERS_MAX 4U    /**< Repeated variables followed in one GetBulk. */
#define HEADROOM           (40U + SETTINGS_COMMUNITY_MAX)  /**< Space kept in front of the variable list. */

/** Object identifier. */
typedef struct
{
  uint32_t sub[OID_MAX];  /**< Sub-identifiers. */
  uint8_t  len;           /**< Number of sub-identifiers. */
} oid_t;

/** One object of the MIB. */
typedef struct
{
  oid_t               oid;       /**< Its identifier. */
  uint8_t             system;    /**< 1..4 = object of the system group, 0 = parameter. */
  const param_desc_t *desc;      /**< Parameter. */
  uint8_t             instance;  /**< Parameter instance. */
} mib_object_t;

/** Position of a walk through the MIB. */
typedef struct
{
  uint8_t system;    /**< Next object of the system group, 1..4; 5 = done. */
  size_t  position;  /**< Parameter table position. */
  uint8_t instance;  /**< Next instance, 0xFF = start with the first one. */
} mib_cursor_t;

/** Bounds of the BER data being read. */
typedef struct
{
  const uint8_t *p;    /**< Read position. */
  const uint8_t *end;  /**< First byte behind the data. */
} reader_t;

/** 1.3.6.1.2.1.1 */
static const uint32_t s_system_prefix[] = { 1U, 3U, 6U, 1U, 2U, 1U, 1U };
/** Third-last sub-identifier of the system objects that are implemented. */
static const uint32_t s_system_items[] = { 1U, 2U, 3U, 5U };
/** 1.3.6.1.4.1.<enterprise>.<product> */
static const uint32_t s_device_prefix[] = { 1U, 3U, 6U, 1U, 4U, 1U, CFG_SNMP_ENTERPRISE_NUMBER, CFG_SNMP_PRODUCT_ID };

#define SYSTEM_PREFIX_LEN  (sizeof(s_system_prefix) / sizeof(s_system_prefix[0]))
#define SYSTEM_ITEMS       (sizeof(s_system_items) / sizeof(s_system_items[0]))
#define DEVICE_PREFIX_LEN  (sizeof(s_device_prefix) / sizeof(s_device_prefix[0]))

/** Request and response buffers. */
static uint8_t s_rx[CFG_SNMP_PACKET_MAX];
static uint8_t s_tx[CFG_SNMP_PACKET_MAX];
/** Write position and limit of the variable list in s_tx. */
static size_t s_tx_len;

/* ========================================================================== */
/* BER reading                                                                */
/* ========================================================================== */

/**
 * @brief  Read tag and length of the next element.
 * @param  r        Reader; advanced behind the element.
 * @param  tag      Receives the tag.
 * @param  content  Receives the start of the content.
 * @param  len      Receives the content length.
 * @return true when a complete element was read.
 */
static bool ber_read(reader_t *r, uint8_t *tag, const uint8_t **content, size_t *len)
{
  size_t length;

  if ((r->end - r->p) < 2)
  {
    return false;
  }
  *tag = r->p[0];
  length = r->p[1];
  r->p += 2;
  if ((length & 0x80U) != 0U)
  {
    size_t count = length & 0x7FU;

    if ((count == 0U) || (count > 2U) || ((size_t)(r->end - r->p) < count))
    {
      return false;
    }
    length = 0U;
    while (count > 0U)
    {
      length = (length << 8) | *r->p;
      r->p++;
      count--;
    }
  }
  if ((size_t)(r->end - r->p) < length)
  {
    return false;
  }
  *content = r->p;
  *len = length;
  r->p += length;
  return true;
}

/**
 * @brief  Read an element with an expected tag.
 * @param  r        Reader.
 * @param  expect   Expected tag.
 * @param  content  Receives the start of the content.
 * @param  len      Receives the content length.
 * @return true when the element has the expected tag.
 */
static bool ber_expect(reader_t *r, uint8_t expect, const uint8_t **content, size_t *len)
{
  uint8_t tag;

  return ber_read(r, &tag, content, len) && (tag == expect);
}

/**
 * @brief  Decode a signed integer.
 * @param  content  Content bytes.
 * @param  len      Number of bytes.
 * @param  value    Receives the value.
 * @return true when the value fits into 32 bits.
 */
static bool ber_int(const uint8_t *content, size_t len, int32_t *value)
{
  uint32_t raw;

  if ((len == 0U) || (len > 4U))
  {
    return false;
  }
  raw = ((content[0] & 0x80U) != 0U) ? 0xFFFFFFFFU : 0U;
  for (size_t i = 0U; i < len; i++)
  {
    raw = (raw << 8) | content[i];
  }
  *value = (int32_t)raw;
  return true;
}

/**
 * @brief  Decode an unsigned integer (Gauge32, Counter32, TimeTicks).
 * @param  content  Content bytes.
 * @param  len      Number of bytes.
 * @param  value    Receives the value.
 * @return true when the value fits into 32 bits.
 */
static bool ber_uint(const uint8_t *content, size_t len, uint32_t *value)
{
  uint32_t raw = 0U;

  if ((len == 0U) || (len > 5U) || ((len == 5U) && (content[0] != 0U)))
  {
    return false;
  }
  for (size_t i = 0U; i < len; i++)
  {
    raw = (raw << 8) | content[i];
  }
  *value = raw;
  return true;
}

/**
 * @brief  Decode an object identifier.
 * @param  content  Content bytes.
 * @param  len      Number of bytes.
 * @param  oid      Receives the identifier.
 * @return true on success.
 */
static bool ber_oid(const uint8_t *content, size_t len, oid_t *oid)
{
  uint32_t value = 0U;

  if (len == 0U)
  {
    return false;
  }
  oid->sub[0] = (uint32_t)content[0] / 40U;
  oid->sub[1] = (uint32_t)content[0] % 40U;
  oid->len = 2U;
  for (size_t i = 1U; i < len; i++)
  {
    value = (value << 7) | (content[i] & 0x7FU);
    if ((content[i] & 0x80U) == 0U)
    {
      if (oid->len >= OID_MAX)
      {
        return false;
      }
      oid->sub[oid->len] = value;
      oid->len++;
      value = 0U;
    }
  }
  return true;
}

/* ========================================================================== */
/* BER writing (variable list, forwards)                                      */
/* ========================================================================== */

/**
 * @brief  Encode a length field.
 * @param  out  Destination, at least 3 bytes.
 * @param  len  Length to encode, below 65536.
 * @return Number of bytes written.
 */
static size_t enc_length(uint8_t *out, size_t len)
{
  if (len < 0x80U)
  {
    out[0] = (uint8_t)len;
    return 1U;
  }
  if (len < 0x100U)
  {
    out[0] = 0x81U;
    out[1] = (uint8_t)len;
    return 2U;
  }
  out[0] = 0x82U;
  out[1] = (uint8_t)(len >> 8);
  out[2] = (uint8_t)len;
  return 3U;
}

/**
 * @brief  Encode the content of an integer in the shortest form.
 * @param  out          Destination, at least 5 bytes.
 * @param  value        Value.
 * @param  is_unsigned  true = value is unsigned.
 * @return Number of bytes written.
 */
static size_t enc_int(uint8_t *out, uint32_t value, bool is_unsigned)
{
  uint8_t bytes[5];
  size_t count = 5U;
  size_t start = 0U;

  bytes[0] = (!is_unsigned && ((value & 0x80000000U) != 0U)) ? 0xFFU : 0x00U;
  bytes[1] = (uint8_t)(value >> 24);
  bytes[2] = (uint8_t)(value >> 16);
  bytes[3] = (uint8_t)(value >> 8);
  bytes[4] = (uint8_t)value;

  /* Drop leading bytes that only repeat the sign. */
  while ((count > 1U) && (((bytes[start] == 0x00U) && ((bytes[start + 1U] & 0x80U) == 0U)) ||
                          ((bytes[start] == 0xFFU) && ((bytes[start + 1U] & 0x80U) != 0U))))
  {
    start++;
    count--;
  }
  (void)memcpy(out, &bytes[start], count);
  return count;
}

/**
 * @brief  Encode the content of an object identifier.
 * @param  out  Destination, at least OID_MAX * 5 bytes.
 * @param  oid  Identifier with at least two sub-identifiers.
 * @return Number of bytes written.
 */
static size_t enc_oid(uint8_t *out, const oid_t *oid)
{
  size_t n = 0U;

  out[n] = (uint8_t)((oid->sub[0] * 40U) + oid->sub[1]);
  n++;
  for (uint8_t i = 2U; i < oid->len; i++)
  {
    uint32_t value = oid->sub[i];
    uint8_t groups[5];
    size_t count = 0U;

    do
    {
      groups[count] = (uint8_t)(value & 0x7FU);
      count++;
      value >>= 7;
    } while (value != 0U);
    while (count > 0U)
    {
      count--;
      out[n] = (uint8_t)(groups[count] | ((count != 0U) ? 0x80U : 0x00U));
      n++;
    }
  }
  return n;
}

/**
 * @brief  Append a variable binding to the response.
 * @param  oid      Name of the variable.
 * @param  tag      Tag of the value.
 * @param  content  Content of the value.
 * @param  len      Length of the content.
 * @return false when the response buffer is full.
 */
static bool append_varbind(const oid_t *oid, uint8_t tag, const uint8_t *content, size_t len)
{
  uint8_t oid_bytes[OID_MAX * 5U];
  uint8_t head[4];
  size_t oid_len = enc_oid(oid_bytes, oid);
  size_t inner = 1U + 1U + oid_len + 1U + ((len < 0x80U) ? 1U : 3U) + len;
  size_t head_len;
  uint8_t *out = &s_tx[s_tx_len];

  if ((s_tx_len + inner + 4U) > sizeof(s_tx))
  {
    return false;
  }
  *out = BER_SEQUENCE;
  out++;
  /* The inner length is recomputed with the real size of the value length. */
  inner = 1U + 1U + oid_len + 1U + enc_length(head, len) + len;
  out += enc_length(out, inner);
  *out = BER_OID;
  out++;
  *out = (uint8_t)oid_len;
  out++;
  (void)memcpy(out, oid_bytes, oid_len);
  out += oid_len;
  *out = tag;
  out++;
  head_len = enc_length(out, len);
  out += head_len;
  if (len > 0U)
  {
    (void)memcpy(out, content, len);
    out += len;
  }
  s_tx_len = (size_t)(out - s_tx);
  return true;
}

/* ========================================================================== */
/* MIB                                                                        */
/* ========================================================================== */

/**
 * @brief  Compare two object identifiers.
 * @param  a  First identifier.
 * @param  b  Second identifier.
 * @return Negative, zero or positive like memcmp().
 */
static int oid_compare(const oid_t *a, const oid_t *b)
{
  uint8_t common = (a->len < b->len) ? a->len : b->len;

  for (uint8_t i = 0U; i < common; i++)
  {
    if (a->sub[i] != b->sub[i])
    {
      return (a->sub[i] < b->sub[i]) ? -1 : 1;
    }
  }
  return (int)a->len - (int)b->len;
}

/**
 * @brief  Build the identifier of a system group object.
 * @param  object  Object; system must be set.
 * @return None
 */
static void system_oid(mib_object_t *object)
{
  (void)memcpy(object->oid.sub, s_system_prefix, sizeof(s_system_prefix));
  object->oid.sub[SYSTEM_PREFIX_LEN] = s_system_items[object->system - 1U];
  object->oid.sub[SYSTEM_PREFIX_LEN + 1U] = 0U;
  object->oid.len = (uint8_t)(SYSTEM_PREFIX_LEN + 2U);
}

/**
 * @brief  Build the identifier of a parameter instance.
 * @param  object  Object; desc and instance must be set.
 * @return None
 */
static void param_oid(mib_object_t *object)
{
  (void)memcpy(object->oid.sub, s_device_prefix, sizeof(s_device_prefix));
  object->oid.sub[DEVICE_PREFIX_LEN] = PARAM_GROUP(object->desc->id);
  object->oid.sub[DEVICE_PREFIX_LEN + 1U] = PARAM_ITEM(object->desc->id);
  object->oid.sub[DEVICE_PREFIX_LEN + 2U] = object->instance;
  object->oid.len = (uint8_t)(DEVICE_PREFIX_LEN + 3U);
}

/**
 * @brief  Produce the next readable object of the MIB in ascending order.
 * @param  cursor  Walk position; start with all members zero except
 *                 system = 1 and instance = 0xFF.
 * @param  object  Receives the object.
 * @return false at the end of the MIB.
 */
static bool mib_step(mib_cursor_t *cursor, mib_object_t *object)
{
  if (cursor->system <= SYSTEM_ITEMS)
  {
    object->system = cursor->system;
    object->desc = NULL;
    object->instance = 0U;
    system_oid(object);
    cursor->system++;
    return true;
  }
  while (cursor->position < param_count())
  {
    const param_desc_t *desc = param_at(cursor->position);
    uint8_t first;
    uint8_t last;

    param_instances(desc, &first, &last);
    if (cursor->instance == 0xFFU)
    {
      cursor->instance = first;
    }
    if (((desc->flags & PARAM_FLAG_READ) != 0U) && ((desc->flags & (PARAM_FLAG_SECRET | PARAM_FLAG_NOSNMP)) == 0U) &&
        (cursor->instance <= last))
    {
      object->system = 0U;
      object->desc = desc;
      object->instance = cursor->instance;
      param_oid(object);
      if (cursor->instance == last)
      {
        cursor->position++;
        cursor->instance = 0xFFU;
      }
      else
      {
        cursor->instance++;
      }
      return true;
    }
    cursor->position++;
    cursor->instance = 0xFFU;
  }
  return false;
}

/**
 * @brief  Find the first object behind an identifier.
 * @param  oid     Identifier.
 * @param  object  Receives the object.
 * @return false when there is none (end of the MIB).
 */
static bool mib_next(const oid_t *oid, mib_object_t *object)
{
  mib_cursor_t cursor = { 1U, 0U, 0xFFU };

  while (mib_step(&cursor, object))
  {
    if (oid_compare(&object->oid, oid) > 0)
    {
      return true;
    }
  }
  return false;
}

/**
 * @brief  Find the object with exactly this identifier.
 * @param  oid        Identifier.
 * @param  object     Receives the object.
 * @param  exception  Receives noSuchObject or noSuchInstance on failure.
 * @return true when the object exists (it may still not be readable).
 */
static bool mib_find(const oid_t *oid, mib_object_t *object, uint8_t *exception)
{
  *exception = SNMP_NO_SUCH_OBJECT;
  object->oid = *oid;
  object->desc = NULL;
  object->system = 0U;

  if ((oid->len == (SYSTEM_PREFIX_LEN + 2U)) &&
      (memcmp(oid->sub, s_system_prefix, sizeof(s_system_prefix)) == 0))
  {
    for (uint8_t i = 0U; i < SYSTEM_ITEMS; i++)
    {
      if (oid->sub[SYSTEM_PREFIX_LEN] == s_system_items[i])
      {
        object->system = (uint8_t)(i + 1U);
        *exception = SNMP_NO_SUCH_INSTANCE;
        return oid->sub[SYSTEM_PREFIX_LEN + 1U] == 0U;
      }
    }
    return false;
  }
  if ((oid->len == (DEVICE_PREFIX_LEN + 3U)) && (memcmp(oid->sub, s_device_prefix, sizeof(s_device_prefix)) == 0) &&
      (oid->sub[DEVICE_PREFIX_LEN] <= 0xFFU) && (oid->sub[DEVICE_PREFIX_LEN + 1U] <= 0xFFU))
  {
    uint8_t first;
    uint8_t last;

    object->desc = param_by_id(PARAM_ID(oid->sub[DEVICE_PREFIX_LEN], oid->sub[DEVICE_PREFIX_LEN + 1U]));
    if ((object->desc != NULL) && ((object->desc->flags & PARAM_FLAG_NOSNMP) != 0U))
    {
      /* Not part of the MIB (calibration). */
      object->desc = NULL;
    }
    if (object->desc == NULL)
    {
      return false;
    }
    *exception = SNMP_NO_SUCH_INSTANCE;
    param_instances(object->desc, &first, &last);
    if ((oid->sub[DEVICE_PREFIX_LEN + 2U] < first) || (oid->sub[DEVICE_PREFIX_LEN + 2U] > last))
    {
      return false;
    }
    object->instance = (uint8_t)oid->sub[DEVICE_PREFIX_LEN + 2U];
    return true;
  }
  return false;
}

/**
 * @brief  Read an object and append it to the response.
 * @param  object  Object.
 * @return ERR_NONE, ERR_TOO_BIG, ERR_NO_SUCH_NAME, ERR_GEN or ERR_UNAVAILABLE.
 */
static int append_object(const mib_object_t *object)
{
  uint8_t content[OID_MAX * 5U];
  param_value_t value;
  param_status_t status;
  size_t len = 0U;
  uint8_t tag = BER_OCTET_STRING;

  if (object->system != 0U)
  {
    const settings_t *settings;
    oid_t device;

    switch (object->system)
    {
      case 1U:
        len = (size_t)snprintf((char *)content, sizeof(content), "%s %s, firmware %s", CFG_DEVICE_VENDOR,
                               CFG_DEVICE_NAME, CFG_FW_VERSION_STRING);
        break;
      case 2U:
        (void)memcpy(device.sub, s_device_prefix, sizeof(s_device_prefix));
        device.len = (uint8_t)DEVICE_PREFIX_LEN;
        tag = BER_OID;
        len = enc_oid(content, &device);
        break;
      case 3U:
        tag = SNMP_TIMETICKS;
        len = enc_int(content, bsp_uptime_s() * 100U, true);
        break;
      default:
        settings = settings_lock();
        len = strlen(settings->hostname);
        (void)memcpy(content, settings->hostname, len);
        settings_unlock(false);
        break;
    }
  }
  else
  {
    if (((object->desc->flags & PARAM_FLAG_READ) == 0U) || ((object->desc->flags & PARAM_FLAG_SECRET) != 0U))
    {
      return ERR_NO_SUCH_NAME;
    }
    status = param_get(object->desc, object->instance, &value);
    if (status == PARAM_ERR_UNAVAILABLE)
    {
      return ERR_UNAVAILABLE;
    }
    if (status != PARAM_OK)
    {
      return ERR_GEN;
    }
    switch ((param_type_t)object->desc->type)
    {
      case PARAM_TYPE_BOOL:
      case PARAM_TYPE_I32:
        tag = BER_INTEGER;
        len = enc_int(content, value.u32, false);
        break;
      case PARAM_TYPE_U32:
        tag = SNMP_GAUGE32;
        len = enc_int(content, value.u32, true);
        break;
      case PARAM_TYPE_IP4:
        tag = SNMP_IPADDRESS;
        len = 4U;
        (void)memcpy(content, value.ip, 4U);
        break;
      case PARAM_TYPE_STRING:
      default:
        len = strlen(value.str);
        (void)memcpy(content, value.str, len);
        break;
    }
  }
  return append_varbind(&object->oid, tag, content, len) ? ERR_NONE : ERR_TOO_BIG;
}

/**
 * @brief  Write a received value to an object.
 * @param  object   Object.
 * @param  tag      Tag of the received value.
 * @param  content  Content of the received value.
 * @param  len      Length of the content.
 * @return ERR_NONE, ERR_NOT_WRITABLE, ERR_WRONG_TYPE, ERR_WRONG_VALUE or
 *         ERR_GEN.
 */
static int write_object(const mib_object_t *object, uint8_t tag, const uint8_t *content, size_t len)
{
  param_value_t value;
  param_status_t status;
  int32_t number = 0;
  uint32_t natural = 0U;
  bool have_number = false;

  if ((object->desc == NULL) || ((object->desc->flags & PARAM_FLAG_WRITE) == 0U))
  {
    return ERR_NOT_WRITABLE;
  }
  (void)memset(&value, 0, sizeof(value));

  if (tag == BER_INTEGER)
  {
    have_number = ber_int(content, len, &number);
    natural = (uint32_t)number;
  }
  else if ((tag == SNMP_GAUGE32) || (tag == SNMP_COUNTER32) || (tag == SNMP_TIMETICKS))
  {
    have_number = ber_uint(content, len, &natural);
    number = (int32_t)natural;
  }
  else
  {
    /* Not a number. */
  }

  switch ((param_type_t)object->desc->type)
  {
    case PARAM_TYPE_BOOL:
    case PARAM_TYPE_U32:
      if (!have_number || ((tag == BER_INTEGER) && (number < 0)))
      {
        return ERR_WRONG_TYPE;
      }
      value.u32 = natural;
      break;
    case PARAM_TYPE_I32:
      if (!have_number)
      {
        return ERR_WRONG_TYPE;
      }
      value.i32 = number;
      break;
    case PARAM_TYPE_IP4:
      if (((tag != SNMP_IPADDRESS) && (tag != BER_OCTET_STRING)) || (len != 4U))
      {
        return ERR_WRONG_TYPE;
      }
      (void)memcpy(value.ip, content, 4U);
      break;
    case PARAM_TYPE_STRING:
    default:
      if ((tag != BER_OCTET_STRING) || (len >= sizeof(value.str)))
      {
        return (tag != BER_OCTET_STRING) ? ERR_WRONG_TYPE : ERR_WRONG_VALUE;
      }
      (void)memcpy(value.str, content, len);
      break;
  }

  status = param_set(object->desc, object->instance, &value);
  if (status == PARAM_OK)
  {
    return ERR_NONE;
  }
  return (status == PARAM_ERR_VALUE) ? ERR_WRONG_VALUE : ERR_GEN;
}

/* ========================================================================== */
/* Message handling                                                           */
/* ========================================================================== */

/**
 * @brief  Put an element in front of the data that starts at *start.
 * @param  start    Index of the first used byte in s_tx; moved down.
 * @param  tag      Tag of the element.
 * @param  content  Content to copy, or NULL when the element wraps the data
 *                  that already follows.
 * @param  len      Content length.
 * @return None
 */
static void prepend(size_t *start, uint8_t tag, const uint8_t *content, size_t len)
{
  uint8_t head[3];
  size_t head_len = enc_length(head, len);

  if (content != NULL)
  {
    *start -= len;
    (void)memcpy(&s_tx[*start], content, len);
  }
  *start -= head_len;
  (void)memcpy(&s_tx[*start], head, head_len);
  *start -= 1U;
  s_tx[*start] = tag;
}

/**
 * @brief  Put an integer element in front of the data that starts at *start.
 * @param  start  Index of the first used byte in s_tx; moved down.
 * @param  value  Value.
 * @return None
 */
static void prepend_int(size_t *start, int32_t value)
{
  uint8_t content[5];
  size_t len = enc_int(content, (uint32_t)value, false);

  prepend(start, BER_INTEGER, content, len);
}

/**
 * @brief  Translate an SNMPv2 error code for an SNMPv1 response.
 * @param  error  SNMPv2 error code.
 * @return SNMPv1 error code.
 */
static int error_v1(int error)
{
  switch (error)
  {
    case ERR_WRONG_TYPE:
    case ERR_WRONG_VALUE:  return ERR_BAD_VALUE;
    case ERR_NOT_WRITABLE: return ERR_NO_SUCH_NAME;
    default:               return error;
  }
}

/**
 * @brief  Process a request in s_rx and build the response in s_tx.
 * @param  rx_len    Length of the request.
 * @param  tx_start  Receives the index of the first byte of the response.
 * @return Length of the response, 0 when the request is to be dropped.
 */
static size_t process(size_t rx_len, size_t *tx_start)
{
  reader_t message = { s_rx, &s_rx[rx_len] };
  reader_t body;
  reader_t pdu;
  reader_t list;
  const uint8_t *content;
  const uint8_t *community;
  const uint8_t *list_content;
  size_t len;
  size_t community_len;
  size_t list_len;
  int32_t version;
  int32_t request_id;
  int32_t field1;
  int32_t field2;
  uint8_t pdu_type;
  const settings_t *settings;
  bool enabled;
  bool read_ok;
  bool write_ok;
  int error = ERR_NONE;
  int32_t error_index = 0;
  int32_t index = 0;
  size_t start;
  oid_t repeaters[BULK_REPEATERS_MAX];
  uint8_t repeater_count = 0U;

  /* Message ::= SEQUENCE { version, community, PDU } */
  if (!ber_expect(&message, BER_SEQUENCE, &content, &len))
  {
    return 0U;
  }
  body.p = content;
  body.end = content + len;
  if (!ber_expect(&body, BER_INTEGER, &content, &len) || !ber_int(content, len, &version) ||
      ((version != 0) && (version != 1)))
  {
    return 0U;
  }
  if (!ber_expect(&body, BER_OCTET_STRING, &community, &community_len) ||
      (community_len >= SETTINGS_COMMUNITY_MAX))
  {
    return 0U;
  }
  if (!ber_read(&body, &pdu_type, &content, &len))
  {
    return 0U;
  }
  pdu.p = content;
  pdu.end = content + len;
  if (!ber_expect(&pdu, BER_INTEGER, &content, &len) || !ber_int(content, len, &request_id) ||
      !ber_expect(&pdu, BER_INTEGER, &content, &len) || !ber_int(content, len, &field1) ||
      !ber_expect(&pdu, BER_INTEGER, &content, &len) || !ber_int(content, len, &field2) ||
      !ber_expect(&pdu, BER_SEQUENCE, &list_content, &list_len))
  {
    return 0U;
  }

  /* Access check; a wrong community is not answered, and nothing is
     answered while the agent is switched off (snmp.enable). */
  settings = settings_lock();
  enabled = (settings->snmp_enable != 0U);
  write_ok = (community_len == strlen(settings->snmp_community_rw)) &&
             (memcmp(community, settings->snmp_community_rw, community_len) == 0);
  read_ok = write_ok || ((community_len == strlen(settings->snmp_community_ro)) &&
                         (memcmp(community, settings->snmp_community_ro, community_len) == 0));
  settings_unlock(false);
  if (!enabled)
  {
    return 0U;
  }
  if (!read_ok || ((pdu_type == PDU_SET) && !write_ok))
  {
    return 0U;
  }
  if ((pdu_type != PDU_GET) && (pdu_type != PDU_GETNEXT) && (pdu_type != PDU_SET) &&
      !((pdu_type == PDU_GETBULK) && (version == 1)))
  {
    return 0U;
  }

  /* The variable list of the response is assembled behind the headroom. */
  s_tx_len = HEADROOM;
  list.p = list_content;
  list.end = list_content + list_len;

  while ((list.p < list.end) && (error == ERR_NONE))
  {
    reader_t binding;
    const uint8_t *value_content;
    size_t value_len;
    uint8_t value_tag;
    uint8_t exception;
    mib_object_t object;
    oid_t oid;

    index++;
    if (!ber_expect(&list, BER_SEQUENCE, &content, &len))
    {
      return 0U;
    }
    binding.p = content;
    binding.end = content + len;
    if (!ber_expect(&binding, BER_OID, &content, &len) || !ber_oid(content, len, &oid) ||
        !ber_read(&binding, &value_tag, &value_content, &value_len))
    {
      return 0U;
    }

    if (pdu_type == PDU_GET)
    {
      if (mib_find(&oid, &object, &exception))
      {
        error = append_object(&object);
        if ((error == ERR_NO_SUCH_NAME) && (version == 1))
        {
          error = append_varbind(&oid, SNMP_NO_SUCH_OBJECT, NULL, 0U) ? ERR_NONE : ERR_TOO_BIG;
        }
        if (error == ERR_UNAVAILABLE)
        {
          /* The object exists but has no value now. */
          if (version == 1)
          {
            error = append_varbind(&oid, SNMP_NO_SUCH_INSTANCE, NULL, 0U) ? ERR_NONE : ERR_TOO_BIG;
          }
          else
          {
            error = ERR_NO_SUCH_NAME;
          }
        }
      }
      else if (version == 1)
      {
        error = append_varbind(&oid, exception, NULL, 0U) ? ERR_NONE : ERR_TOO_BIG;
      }
      else
      {
        error = ERR_NO_SUCH_NAME;
      }
    }
    else if (pdu_type == PDU_SET)
    {
      if (mib_find(&oid, &object, &exception))
      {
        error = write_object(&object, value_tag, value_content, value_len);
      }
      else
      {
        error = ERR_NOT_WRITABLE;
      }
      if ((error == ERR_NONE) && !append_varbind(&oid, value_tag, value_content, value_len))
      {
        error = ERR_TOO_BIG;
      }
    }
    else if ((pdu_type == PDU_GETBULK) && (index > field1))
    {
      /* Repeated variable: handled after the list was read. */
      if (repeater_count < BULK_REPEATERS_MAX)
      {
        repeaters[repeater_count] = oid;
        repeater_count++;
      }
    }
    else
    {
      /* GetNext, and the non-repeated variables of GetBulk. Objects whose
         value is not available now are passed over, so that a walk does not
         stop at them. */
      oid_t cursor = oid;
      bool found = mib_next(&cursor, &object);

      error = ERR_UNAVAILABLE;
      while (found && (error == ERR_UNAVAILABLE))
      {
        size_t mark = s_tx_len;

        error = append_object(&object);
        if (error == ERR_UNAVAILABLE)
        {
          s_tx_len = mark;
          cursor = object.oid;
          found = mib_next(&cursor, &object);
        }
      }
      if (found)
      {
        /* error holds the result of the object that was appended. */
      }
      else if (version == 1)
      {
        error = append_varbind(&oid, SNMP_END_OF_MIB_VIEW, NULL, 0U) ? ERR_NONE : ERR_TOO_BIG;
      }
      else
      {
        error = ERR_NO_SUCH_NAME;
      }
    }
    if (error != ERR_NONE)
    {
      error_index = index;
    }
  }

  if ((pdu_type == PDU_GETBULK) && (error == ERR_NONE))
  {
    bool room = true;
    bool any = (repeater_count > 0U);

    for (int32_t repetition = 0; room && any && (repetition < field2); repetition++)
    {
      any = false;
      for (uint8_t i = 0U; room && (i < repeater_count); i++)
      {
        mib_object_t object;
        size_t mark = s_tx_len;

        if (mib_next(&repeaters[i], &object))
        {
          int result = append_object(&object);

          room = (result != ERR_TOO_BIG);
          if ((result == ERR_GEN) || (result == ERR_UNAVAILABLE))
          {
            /* Keep walking past an object that cannot be read right now. */
            s_tx_len = mark;
          }
          repeaters[i] = object.oid;
          any = true;
        }
        else
        {
          room = append_varbind(&repeaters[i], SNMP_END_OF_MIB_VIEW, NULL, 0U);
        }
      }
    }
    /* A response that is cut short because the buffer is full is valid. */
  }

  if (error != ERR_NONE)
  {
    /* An error response returns the variable list of the request. */
    if ((HEADROOM + list_len) > sizeof(s_tx))
    {
      list_len = 0U;
      error = ERR_TOO_BIG;
      error_index = 0;
    }
    (void)memcpy(&s_tx[HEADROOM], list_content, list_len);
    s_tx_len = HEADROOM + list_len;
    if (version == 0)
    {
      error = error_v1(error);
    }
  }

  /* Wrap the variable list, innermost element first. */
  start = HEADROOM;
  prepend(&start, BER_SEQUENCE, NULL, s_tx_len - start);
  prepend_int(&start, error_index);
  prepend_int(&start, error);
  prepend_int(&start, request_id);
  prepend(&start, PDU_RESPONSE, NULL, s_tx_len - start);
  prepend(&start, BER_OCTET_STRING, community, community_len);
  prepend_int(&start, version);
  prepend(&start, BER_SEQUENCE, NULL, s_tx_len - start);

  *tx_start = start;
  return s_tx_len - start;
}

/**
 * @brief  Task function of the SNMP agent. Never returns.
 * @param  argument  Not used.
 * @return None
 */
void snmp_agent_task(void *argument)
{
  struct sockaddr_in address;
  int sock = -1;

  (void)argument;

  /* The network task brings up the stack. */
  while (!net_is_started())
  {
    vTaskDelay(pdMS_TO_TICKS(200U));
  }

  for (;;)
  {
    struct sockaddr_in peer;
    socklen_t peer_len = sizeof(peer);
    size_t start = 0U;
    size_t tx_len;
    int rx_len;

    if (sock < 0)
    {
      sock = lwip_socket(AF_INET, SOCK_DGRAM, 0);
      (void)memset(&address, 0, sizeof(address));
      address.sin_family = AF_INET;
      address.sin_port = lwip_htons(CFG_SNMP_PORT);
      address.sin_addr.s_addr = INADDR_ANY;
      if ((sock < 0) || (lwip_bind(sock, (struct sockaddr *)&address, sizeof(address)) < 0))
      {
        if (sock >= 0)
        {
          (void)lwip_close(sock);
          sock = -1;
        }
        vTaskDelay(pdMS_TO_TICKS(1000U));
        continue;
      }
    }

    rx_len = lwip_recvfrom(sock, s_rx, sizeof(s_rx), 0, (struct sockaddr *)&peer, &peer_len);
    if (rx_len <= 0)
    {
      (void)lwip_close(sock);
      sock = -1;
      continue;
    }
    tx_len = process((size_t)rx_len, &start);
    if (tx_len > 0U)
    {
      (void)lwip_sendto(sock, &s_tx[start], tx_len, 0, (struct sockaddr *)&peer, peer_len);
    }
  }
}
