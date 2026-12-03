/**
 * @file    usb_cdc.c
 * @brief   Minimal USB CDC-ACM (virtual COM port) device on the HAL2 PCD driver.
 *
 * Endpoints: EP0 control, EP1 OUT/IN bulk data (64 B), EP2 IN interrupt notification.
 * USB clock: HSI144/3 (HSIDIV3); CRS trims HSI144 from the host SOF.
 */
#include "usb_cdc.h"

#include <string.h>

#include "CONFIG.h"
#include "stm32_hal.h"

#define EP0_MPS            64U
#define CDC_DATA_MPS       64U
#define CDC_NOTIF_MPS      8U
#define CDC_EP_DATA_OUT    0x01U
#define CDC_EP_DATA_IN     0x81U
#define CDC_EP_NOTIF_IN    0x82U
#define CDC_TX_CHUNK       (CDC_DATA_MPS - 1U) /* always a short packet: no ZLP handling needed */

/* PMA layout: buffer descriptor table occupies 0x00..0x3F (8 channels x 8 bytes) */
#define PMA_EP0_OUT        0x040U
#define PMA_EP0_IN         0x080U
#define PMA_EP1_OUT        0x0C0U
#define PMA_EP1_IN         0x100U
#define PMA_EP2_IN         0x140U

#define REQ_DIR_IN         0x80U
#define REQ_TYPE_MASK      0x60U
#define REQ_TYPE_STANDARD  0x00U
#define REQ_TYPE_CLASS     0x20U
#define REQ_RECIP_MASK     0x1FU
#define REQ_RECIP_ENDPOINT 0x02U

#define STR_IDX_LANG       0U
#define STR_IDX_MANUF      1U
#define STR_IDX_PRODUCT    2U
#define STR_IDX_SERIAL     3U

#define CDC_CONFIG_DESC_LEN 75U

#if ((CFG_CDC_TX_BUFFER_SIZE & (CFG_CDC_TX_BUFFER_SIZE - 1U)) != 0U) || \
    ((CFG_CDC_RX_BUFFER_SIZE & (CFG_CDC_RX_BUFFER_SIZE - 1U)) != 0U)
#error "CDC ring buffer sizes must be powers of 2"
#endif

typedef enum
{
  EP0_IDLE = 0,
  EP0_DATA_IN,
  EP0_DATA_OUT,
  EP0_STATUS_IN,
  EP0_STATUS_OUT,
} ep0_state_t;

typedef struct
{
  uint8_t  bmRequestType;
  uint8_t  bRequest;
  uint16_t wValue;
  uint16_t wIndex;
  uint16_t wLength;
} usb_setup_t;

static const uint8_t s_device_desc[18] = {
  18, 0x01,                     /* bLength, DEVICE */
  0x00, 0x02,                   /* bcdUSB 2.00 */
  0xEF, 0x02, 0x01,             /* Misc / Common / IAD */
  EP0_MPS,
  (uint8_t)(CFG_USB_VID & 0xFFU), (uint8_t)(CFG_USB_VID >> 8),
  (uint8_t)(CFG_USB_PID & 0xFFU), (uint8_t)(CFG_USB_PID >> 8),
  (uint8_t)(CFG_USB_BCD_DEVICE & 0xFFU), (uint8_t)(CFG_USB_BCD_DEVICE >> 8),
  STR_IDX_MANUF, STR_IDX_PRODUCT, STR_IDX_SERIAL,
  1,                            /* bNumConfigurations */
};

static const uint8_t s_config_desc[CDC_CONFIG_DESC_LEN] = {
  /* Configuration */
  9, 0x02, CDC_CONFIG_DESC_LEN, 0, 2, 1, 0, 0x80, (uint8_t)(CFG_USB_MAX_POWER_MA / 2U),
  /* Interface association: CDC comm + data */
  8, 0x0B, 0, 2, 0x02, 0x02, 0x01, 0,
  /* Interface 0: CDC communication, ACM, 1 endpoint */
  9, 0x04, 0, 0, 1, 0x02, 0x02, 0x01, 0,
  5, 0x24, 0x00, 0x10, 0x01,    /* Header functional, CDC 1.10 */
  5, 0x24, 0x01, 0x00, 1,       /* Call management: data interface 1 */
  4, 0x24, 0x02, 0x02,          /* ACM: line coding + control line state */
  5, 0x24, 0x06, 0, 1,          /* Union: master 0, slave 1 */
  7, 0x05, CDC_EP_NOTIF_IN, 0x03, CDC_NOTIF_MPS, 0, 16,
  /* Interface 1: CDC data, 2 endpoints */
  9, 0x04, 1, 0, 2, 0x0A, 0x00, 0x00, 0,
  7, 0x05, CDC_EP_DATA_OUT, 0x02, CDC_DATA_MPS, 0, 0,
  7, 0x05, CDC_EP_DATA_IN, 0x02, CDC_DATA_MPS, 0, 0,
};

static hal_pcd_handle_t s_pcd;
#if CFG_USB_CRS_ENABLE
static hal_crs_handle_t s_crs;
#endif

static volatile bool s_configured;
static volatile bool s_dtr;
static uint8_t       s_config_value;
static uint8_t       s_line_coding[7] = { 0x00, 0xC2, 0x01, 0x00, 0, 0, 8 }; /* 115200 8N1 */

static ep0_state_t    s_ep0_state;
static uint8_t        s_ep0_buf[128];
static const uint8_t *s_ep0_ptr;
static uint32_t       s_ep0_rem;
static uint32_t       s_ep0_chunk;
static bool           s_ep0_zlp;
static usb_setup_t    s_ep0_req;

static uint8_t           s_tx_ring[CFG_CDC_TX_BUFFER_SIZE];
static volatile uint32_t s_tx_head;
static volatile uint32_t s_tx_tail;
static volatile bool     s_tx_busy;
static uint8_t           s_tx_pkt[CDC_DATA_MPS];

static uint8_t           s_rx_ring[CFG_CDC_RX_BUFFER_SIZE];
static volatile uint32_t s_rx_head;
static volatile uint32_t s_rx_tail;
static uint8_t           s_rx_pkt[CDC_DATA_MPS];

/* ------------------------------------------------------------------------- */

static void ep0_send_chunk(void)
{
  s_ep0_chunk = (s_ep0_rem > EP0_MPS) ? EP0_MPS : s_ep0_rem;
  (void)HAL_PCD_SetEndpointTransmit(&s_pcd, 0x80U, (uint8_t *)s_ep0_ptr, s_ep0_chunk);
}

static void ep0_send_data(const uint8_t *data, uint32_t len)
{
  if (len > s_ep0_req.wLength)
  {
    len = s_ep0_req.wLength;
  }
  s_ep0_ptr   = data;
  s_ep0_rem   = len;
  s_ep0_zlp   = (len < s_ep0_req.wLength) && ((len % EP0_MPS) == 0U);
  s_ep0_state = EP0_DATA_IN;
  ep0_send_chunk();
}

static void ep0_send_status(void)
{
  s_ep0_state = EP0_STATUS_IN;
  (void)HAL_PCD_SetEndpointTransmit(&s_pcd, 0x80U, NULL, 0U);
}

static void ep0_stall(void)
{
  s_ep0_state = EP0_IDLE;
  (void)HAL_PCD_SetEndpointStall(&s_pcd, 0x80U);
  (void)HAL_PCD_SetEndpointStall(&s_pcd, 0x00U);
}

static uint32_t make_string_desc(uint8_t index, uint8_t *buf, uint32_t size)
{
  char        serial[25];
  const char *s;

  switch (index)
  {
    case STR_IDX_LANG:
      buf[0] = 4;
      buf[1] = 0x03;
      buf[2] = 0x09;
      buf[3] = 0x04;
      return 4U;
    case STR_IDX_MANUF:
      s = CFG_USB_MANUFACTURER_STR;
      break;
    case STR_IDX_PRODUCT:
      s = CFG_USB_PRODUCT_STR;
      break;
    case STR_IDX_SERIAL:
    {
      static const char hex[] = "0123456789ABCDEF";
      uint32_t uid[3] = { LL_GetUID_Word0(), LL_GetUID_Word1(), LL_GetUID_Word2() };
      for (uint32_t i = 0; i < 24U; i++)
      {
        serial[i] = hex[(uid[i / 8U] >> (28U - (4U * (i % 8U)))) & 0xFU];
      }
      serial[24] = '\0';
      s = serial;
      break;
    }
    default:
      return 0U;
  }

  uint32_t len = 2U;
  while ((*s != '\0') && ((len + 2U) <= size))
  {
    buf[len++] = (uint8_t)*s++;
    buf[len++] = 0U;
  }
  buf[0] = (uint8_t)len;
  buf[1] = 0x03;
  return len;
}

static void cdc_open_data_endpoints(void)
{
  (void)HAL_PCD_OpenEndpoint(&s_pcd, CDC_EP_DATA_OUT, CDC_DATA_MPS, HAL_PCD_EP_TYPE_BULK);
  (void)HAL_PCD_OpenEndpoint(&s_pcd, CDC_EP_DATA_IN, CDC_DATA_MPS, HAL_PCD_EP_TYPE_BULK);
  (void)HAL_PCD_OpenEndpoint(&s_pcd, CDC_EP_NOTIF_IN, CDC_NOTIF_MPS, HAL_PCD_EP_TYPE_INTR);
  (void)HAL_PCD_SetEndpointReceive(&s_pcd, CDC_EP_DATA_OUT, s_rx_pkt, CDC_DATA_MPS);
}

static void cdc_close_data_endpoints(void)
{
  (void)HAL_PCD_CloseEndpoint(&s_pcd, CDC_EP_DATA_OUT);
  (void)HAL_PCD_CloseEndpoint(&s_pcd, CDC_EP_DATA_IN);
  (void)HAL_PCD_CloseEndpoint(&s_pcd, CDC_EP_NOTIF_IN);
}

static void cdc_kick_tx(void)
{
  if (!s_configured || s_tx_busy || (s_tx_head == s_tx_tail))
  {
    return;
  }

  uint32_t n    = 0U;
  uint32_t tail = s_tx_tail;
  while ((n < CDC_TX_CHUNK) && (tail != s_tx_head))
  {
    s_tx_pkt[n++] = s_tx_ring[tail & (CFG_CDC_TX_BUFFER_SIZE - 1U)];
    tail++;
  }
  s_tx_tail = tail;
  s_tx_busy = true;
  (void)HAL_PCD_SetEndpointTransmit(&s_pcd, CDC_EP_DATA_IN, s_tx_pkt, n);
}

static void handle_standard_request(const usb_setup_t *req)
{
  static uint8_t reply[2];

  switch (req->bRequest)
  {
    case 0x00: /* GET_STATUS */
      reply[0] = 0U;
      reply[1] = 0U;
      ep0_send_data(reply, 2U);
      break;

    case 0x01: /* CLEAR_FEATURE */
    case 0x03: /* SET_FEATURE */
      if (((req->bmRequestType & REQ_RECIP_MASK) == REQ_RECIP_ENDPOINT) && (req->wValue == 0U))
      {
        uint8_t ep = (uint8_t)req->wIndex;
        if (req->bRequest == 0x03U)
        {
          (void)HAL_PCD_SetEndpointStall(&s_pcd, ep);
        }
        else
        {
          (void)HAL_PCD_ClearEndpointStall(&s_pcd, ep);
        }
      }
      ep0_send_status();
      break;

    case 0x05: /* SET_ADDRESS - applied by the PCD driver after the status stage */
      (void)HAL_PCD_SetDeviceAddress(&s_pcd, (uint8_t)(req->wValue & 0x7FU));
      ep0_send_status();
      break;

    case 0x06: /* GET_DESCRIPTOR */
      switch (req->wValue >> 8)
      {
        case 0x01:
          ep0_send_data(s_device_desc, sizeof(s_device_desc));
          break;
        case 0x02:
          ep0_send_data(s_config_desc, sizeof(s_config_desc));
          break;
        case 0x03:
        {
          uint32_t len = make_string_desc((uint8_t)req->wValue, s_ep0_buf, sizeof(s_ep0_buf));
          if (len == 0U)
          {
            ep0_stall();
          }
          else
          {
            ep0_send_data(s_ep0_buf, len);
          }
          break;
        }
        default: /* device qualifier etc.: full-speed only device */
          ep0_stall();
          break;
      }
      break;

    case 0x08: /* GET_CONFIGURATION */
      reply[0] = s_config_value;
      ep0_send_data(reply, 1U);
      break;

    case 0x09: /* SET_CONFIGURATION */
      if (req->wValue > 1U)
      {
        ep0_stall();
        break;
      }
      if (s_configured)
      {
        cdc_close_data_endpoints();
        s_configured = false;
        s_dtr        = false;
      }
      s_config_value = (uint8_t)req->wValue;
      if (s_config_value == 1U)
      {
        s_tx_busy = false;
        cdc_open_data_endpoints();
        s_configured = true;
      }
      ep0_send_status();
      break;

    case 0x0A: /* GET_INTERFACE */
      reply[0] = 0U;
      ep0_send_data(reply, 1U);
      break;

    case 0x0B: /* SET_INTERFACE */
      ep0_send_status();
      break;

    default:
      ep0_stall();
      break;
  }
}

static void handle_class_request(const usb_setup_t *req)
{
  switch (req->bRequest)
  {
    case 0x20: /* SET_LINE_CODING */
      if ((req->wLength == 0U) || (req->wLength > sizeof(s_ep0_buf)))
      {
        ep0_stall();
        break;
      }
      s_ep0_state = EP0_DATA_OUT;
      (void)HAL_PCD_SetEndpointReceive(&s_pcd, 0x00U, s_ep0_buf, req->wLength);
      break;

    case 0x21: /* GET_LINE_CODING */
      ep0_send_data(s_line_coding, sizeof(s_line_coding));
      break;

    case 0x22: /* SET_CONTROL_LINE_STATE */
      s_dtr = ((req->wValue & 0x01U) != 0U);
      ep0_send_status();
      break;

    case 0x23: /* SEND_BREAK */
      ep0_send_status();
      break;

    default:
      ep0_stall();
      break;
  }
}

/* ---------------------------- PCD callbacks ------------------------------ */

void HAL_PCD_ResetCallback(hal_pcd_handle_t *hpcd)
{
  s_configured   = false;
  s_dtr          = false;
  s_tx_busy      = false;
  s_config_value = 0U;
  s_ep0_state    = EP0_IDLE;

  (void)HAL_PCD_OpenEndpoint(hpcd, 0x00U, EP0_MPS, HAL_PCD_EP_TYPE_CTRL);
  (void)HAL_PCD_OpenEndpoint(hpcd, 0x80U, EP0_MPS, HAL_PCD_EP_TYPE_CTRL);
}

void HAL_PCD_SetupStageCallback(hal_pcd_handle_t *hpcd)
{
  const uint8_t *p = (const uint8_t *)hpcd->setup;

  s_ep0_req.bmRequestType = p[0];
  s_ep0_req.bRequest      = p[1];
  s_ep0_req.wValue        = (uint16_t)(p[2] | (p[3] << 8));
  s_ep0_req.wIndex        = (uint16_t)(p[4] | (p[5] << 8));
  s_ep0_req.wLength       = (uint16_t)(p[6] | (p[7] << 8));

  switch (s_ep0_req.bmRequestType & REQ_TYPE_MASK)
  {
    case REQ_TYPE_STANDARD:
      handle_standard_request(&s_ep0_req);
      break;
    case REQ_TYPE_CLASS:
      handle_class_request(&s_ep0_req);
      break;
    default:
      ep0_stall();
      break;
  }
}

void HAL_PCD_DataInStageCallback(hal_pcd_handle_t *hpcd, uint8_t ep_num)
{
  if (ep_num == 0U)
  {
    if (s_ep0_state == EP0_DATA_IN)
    {
      s_ep0_ptr += s_ep0_chunk;
      s_ep0_rem -= s_ep0_chunk;
      if (s_ep0_rem > 0U)
      {
        ep0_send_chunk();
      }
      else if (s_ep0_zlp)
      {
        s_ep0_zlp   = false;
        s_ep0_chunk = 0U;
        (void)HAL_PCD_SetEndpointTransmit(hpcd, 0x80U, NULL, 0U);
      }
      else
      {
        s_ep0_state = EP0_STATUS_OUT;
        (void)HAL_PCD_SetEndpointReceive(hpcd, 0x00U, NULL, 0U);
      }
    }
    else
    {
      s_ep0_state = EP0_IDLE;
    }
  }
  else if (ep_num == (CDC_EP_DATA_IN & 0x7FU))
  {
    s_tx_busy = false;
    cdc_kick_tx();
  }
}

void HAL_PCD_DataOutStageCallback(hal_pcd_handle_t *hpcd, uint8_t ep_num)
{
  if (ep_num == 0U)
  {
    if (s_ep0_state == EP0_DATA_OUT)
    {
      if ((s_ep0_req.bRequest == 0x20U) && (s_ep0_req.wLength >= sizeof(s_line_coding)))
      {
        memcpy(s_line_coding, s_ep0_buf, sizeof(s_line_coding));
      }
      ep0_send_status();
    }
  }
  else if (ep_num == CDC_EP_DATA_OUT)
  {
    uint32_t n = HAL_PCD_EP_GetRxCount(hpcd, CDC_EP_DATA_OUT);
    for (uint32_t i = 0; i < n; i++)
    {
      if ((s_rx_head - s_rx_tail) < CFG_CDC_RX_BUFFER_SIZE)
      {
        s_rx_ring[s_rx_head & (CFG_CDC_RX_BUFFER_SIZE - 1U)] = s_rx_pkt[i];
        s_rx_head++;
      }
    }
    (void)HAL_PCD_SetEndpointReceive(hpcd, CDC_EP_DATA_OUT, s_rx_pkt, CDC_DATA_MPS);
  }
}

void USB_DRD_FS_IRQHandler(void)
{
  HAL_PCD_IRQHandler(&s_pcd);
}

/* ------------------------------ Public API ------------------------------- */

bool cdc_init(void)
{
  hal_pcd_config_t cfg = { 0 };

  if (HAL_PCD_Init(&s_pcd, HAL_PCD_DRD_FS) != HAL_OK)
  {
    return false;
  }
  HAL_RCC_USB_EnableClock();
  if (HAL_RCC_CK48_SetKernelClkSource(HAL_RCC_CK48_CLK_SRC_HSIDIV3) != HAL_OK)
  {
    return false;
  }

  cfg.phy_interface            = HAL_PCD_PHY_EMBEDDED_FS;
  cfg.pcd_speed                = HAL_PCD_SPEED_FS;
  cfg.dma_enable               = HAL_PCD_DMA_DISABLED;
  cfg.sof_enable               = HAL_PCD_SOF_DISABLED;
  cfg.lpm_enable               = HAL_PCD_LPM_DISABLED;
  cfg.battery_charging_enable  = HAL_PCD_BCD_DISABLED;
  cfg.vbus_sensing_enable      = HAL_PCD_VBUS_SENSE_DISABLED;
  cfg.bulk_doublebuffer_enable = HAL_PCD_BULK_DB_DISABLED;
  if (HAL_PCD_SetConfig(&s_pcd, &cfg) != HAL_OK)
  {
    return false;
  }

  (void)HAL_PCD_PMAConfig(&s_pcd, 0x00U, HAL_PCD_SNG_BUF, PMA_EP0_OUT);
  (void)HAL_PCD_PMAConfig(&s_pcd, 0x80U, HAL_PCD_SNG_BUF, PMA_EP0_IN);
  (void)HAL_PCD_PMAConfig(&s_pcd, CDC_EP_DATA_OUT, HAL_PCD_SNG_BUF, PMA_EP1_OUT);
  (void)HAL_PCD_PMAConfig(&s_pcd, CDC_EP_DATA_IN, HAL_PCD_SNG_BUF, PMA_EP1_IN);
  (void)HAL_PCD_PMAConfig(&s_pcd, CDC_EP_NOTIF_IN, HAL_PCD_SNG_BUF, PMA_EP2_IN);

#if CFG_USB_CRS_ENABLE
  {
    hal_crs_config_t crs_cfg;

    HAL_RCC_CRS_EnableClock();
    if (HAL_CRS_Init(&s_crs, HAL_CRS1) != HAL_OK)
    {
      return false;
    }
    crs_cfg.divider               = HAL_CRS_SYNC_DIV1;
    crs_cfg.source                = HAL_CRS_SYNC_SOURCE_USB;
    crs_cfg.polarity              = HAL_CRS_SYNC_POLARITY_RISING;
    crs_cfg.reload                = HAL_CRS_RELOAD_DEFAULT_VALUE;
    crs_cfg.frequency_error_limit = HAL_CRS_ERRORLIMIT_DEFAULT_VALUE;
    crs_cfg.trimming              = HAL_CRS_TRIMMING_DEFAULT_VALUE;
    crs_cfg.auto_trimming         = HAL_CRS_AUTO_TRIMMING_ENABLE;
    if ((HAL_CRS_SetConfig(&s_crs, &crs_cfg) != HAL_OK) || (HAL_CRS_StartSync(&s_crs) != HAL_OK))
    {
      return false;
    }
  }
#endif

  HAL_CORTEX_NVIC_SetPriority(USB_DRD_FS_IRQn, (hal_cortex_nvic_preemp_priority_t)CFG_USB_IRQ_PRIORITY,
                              HAL_CORTEX_NVIC_SUB_PRIORITY_0);
  HAL_CORTEX_NVIC_EnableIRQ(USB_DRD_FS_IRQn);

  return HAL_PCD_Start(&s_pcd) == HAL_OK;
}

bool cdc_is_configured(void)
{
  return s_configured;
}

bool cdc_is_open(void)
{
  return s_configured && s_dtr;
}

size_t cdc_write(const void *data, size_t len)
{
  const uint8_t *p       = (const uint8_t *)data;
  size_t         written = 0U;
  uint32_t       start   = HAL_GetTick();

  while ((written < len) && cdc_is_open())
  {
    if ((s_tx_head - s_tx_tail) < CFG_CDC_TX_BUFFER_SIZE)
    {
      s_tx_ring[s_tx_head & (CFG_CDC_TX_BUFFER_SIZE - 1U)] = p[written++];
      s_tx_head++;
      start = HAL_GetTick();
    }
    else
    {
      HAL_CORTEX_NVIC_DisableIRQ(USB_DRD_FS_IRQn);
      cdc_kick_tx();
      HAL_CORTEX_NVIC_EnableIRQ(USB_DRD_FS_IRQn);
      if ((HAL_GetTick() - start) > CFG_CDC_WRITE_TIMEOUT_MS)
      {
        break;
      }
    }
  }

  HAL_CORTEX_NVIC_DisableIRQ(USB_DRD_FS_IRQn);
  cdc_kick_tx();
  HAL_CORTEX_NVIC_EnableIRQ(USB_DRD_FS_IRQn);
  return written;
}

void cdc_write_str(const char *s)
{
  (void)cdc_write(s, strlen(s));
}

int cdc_getc(void)
{
  if (s_rx_tail == s_rx_head)
  {
    return -1;
  }
  int c = s_rx_ring[s_rx_tail & (CFG_CDC_RX_BUFFER_SIZE - 1U)];
  s_rx_tail++;
  return c;
}

bool cdc_crs_synced(void)
{
#if CFG_USB_CRS_ENABLE
  return (CRS->ISR & CRS_ISR_SYNCOKF) != 0U;
#else
  return false;
#endif
}
