/**
 * @file    usb_msc.c
 * @brief   USB service: memory stick on the front USB-A connector.
 *
 * The USBX storage class opens the FAT volume with FileX by itself; the
 * FX_MEDIA object is part of the media table of the class.
 */

#include "usb_msc.h"

#include <stddef.h>
#include <string.h>

#include "CONFIG.h"
#include "fw_update.h"
#include "syslog.h"
#include "usb_role.h"

#include "fx_api.h"
#include "ux_api.h"
#include "ux_host_class_storage.h"

/** true once the mounted stick was examined. */
static bool s_handled;
/** File read buffer. */
static uint8_t s_buffer[CFG_USB_FILE_BUFFER_BYTES];
/** Name of the directory entry being examined. */
static CHAR s_entry[FX_MAX_LONG_NAME_LEN];
/** Names of the firmware files found in the root directory. */
static char s_names[CFG_FWUP_USB_FILES_MAX][CFG_FWUP_USB_NAME_MAX];
/** File being read. */
static FX_FILE s_file;

/**
 * @brief  Find the FileX media of a mounted memory stick.
 * @param  None
 * @return Media, or NULL when no volume is mounted.
 */
static FX_MEDIA *mounted_media(void)
{
  UX_HOST_CLASS *host_class;
  UX_HOST_CLASS_STORAGE *storage;
  UX_HOST_CLASS_STORAGE_MEDIA *table;

  if ((usb_role_current() != USB_ROLE_HOST) || (_ux_system_host == UX_NULL))
  {
    return NULL;
  }
  if ((ux_host_stack_class_get(_ux_system_host_class_storage_name, &host_class) != UX_SUCCESS) ||
      (ux_host_stack_class_instance_get(host_class, 0U, (VOID **)&storage) != UX_SUCCESS) ||
      (storage->ux_host_class_storage_state != UX_HOST_CLASS_INSTANCE_LIVE))
  {
    return NULL;
  }
  table = (UX_HOST_CLASS_STORAGE_MEDIA *)host_class->ux_host_class_media;
  if (table == UX_NULL)
  {
    return NULL;
  }
  for (uint32_t i = 0U; i < UX_HOST_CLASS_STORAGE_MAX_MEDIA; i++)
  {
    if ((table[i].ux_host_class_storage_media_status == UX_HOST_CLASS_STORAGE_MEDIA_MOUNTED) &&
        (table[i].ux_host_class_storage_media.fx_media_id == FX_MEDIA_ID))
    {
      return &table[i].ux_host_class_storage_media;
    }
  }
  return NULL;
}

/**
 * @brief  Collect the names of the firmware files in the root directory:
 *         files whose name follows CFG_FWUP_USB_FILE_NAME. At most
 *         CFG_FWUP_USB_FILES_MAX names are kept, in directory order.
 * @param  media  Mounted volume.
 * @return Number of names stored in s_names.
 */
static uint32_t find_firmware_files(FX_MEDIA *media)
{
  uint32_t count = 0U;
  UINT attributes = 0U;
  UINT status = fx_directory_first_full_entry_find(media, s_entry, &attributes, FX_NULL, FX_NULL, FX_NULL, FX_NULL,
                                                   FX_NULL, FX_NULL, FX_NULL);

  while ((status == FX_SUCCESS) && (count < CFG_FWUP_USB_FILES_MAX))
  {
    if (((attributes & (FX_DIRECTORY | FX_VOLUME)) == 0U) && (strlen(s_entry) < CFG_FWUP_USB_NAME_MAX) &&
        fw_store_file_name_matches(s_entry))
    {
      (void)strcpy(s_names[count], s_entry);
      count++;
    }
    status = fx_directory_next_full_entry_find(media, s_entry, &attributes, FX_NULL, FX_NULL, FX_NULL, FX_NULL,
                                               FX_NULL, FX_NULL, FX_NULL);
  }
  return count;
}

/**
 * @brief  Read and check the image header at the start of a file.
 * @param  media   Mounted volume.
 * @param  name    File name in the root directory.
 * @param  header  Receives the header.
 * @return true when the file starts with a valid header for this product.
 */
static bool read_file_header(FX_MEDIA *media, const char *name, fw_image_header_t *header)
{
  ULONG actual = 0U;
  bool read;

  if (fx_file_open(media, &s_file, (CHAR *)name, FX_OPEN_FOR_READ) != FX_SUCCESS)
  {
    return false;
  }
  read = (fx_file_read(&s_file, s_buffer, FW_IMAGE_HEADER_SIZE, &actual) == FX_SUCCESS) &&
         (actual == FW_IMAGE_HEADER_SIZE);
  (void)fx_file_close(&s_file);
  if (!read)
  {
    return false;
  }
  (void)memcpy(header, s_buffer, sizeof(*header));
  return fw_store_check_header(header) == FW_OK;
}

/**
 * @brief  Copy a file into the download slot through the firmware update
 *         service, which checks the stored image.
 * @param  media  Mounted volume.
 * @param  name   File name in the root directory.
 * @return ::FW_OK when the image is stored and intact.
 */
static fw_result_t copy_file(FX_MEDIA *media, const char *name)
{
  fw_result_t result;
  ULONG actual = 0U;
  ULONG64 size;

  if (fx_file_open(media, &s_file, (CHAR *)name, FX_OPEN_FOR_READ) != FX_SUCCESS)
  {
    return FW_ERR_PARAM;
  }
  size = s_file.fx_file_current_file_size;
  result = (size > 0xFFFFFFFFULL) ? FW_ERR_SIZE : fw_update_begin((uint32_t)size);
  if (result != FW_OK)
  {
    /* Not started, for example because a web upload is in progress. */
    (void)fx_file_close(&s_file);
    return result;
  }
  while (result == FW_OK)
  {
    if ((fx_file_read(&s_file, s_buffer, sizeof(s_buffer), &actual) != FX_SUCCESS) || (actual == 0U))
    {
      /* End of file, or the stick was removed; the size check of
         fw_update_finish() tells the two apart. */
      result = fw_update_finish();
      break;
    }
    result = fw_update_write(s_buffer, (uint32_t)actual);
  }
  (void)fx_file_close(&s_file);

  if (result != FW_OK)
  {
    fw_update_abort();
  }
  return result;
}

/**
 * @brief  Take the firmware file of a stick: of the files named after
 *         CFG_FWUP_USB_FILE_NAME the one with a valid header and the highest
 *         version is copied into the download slot and, with
 *         CFG_FWUP_USB_AUTO_INSTALL, installed. A file whose header equals
 *         the one in the download slot was taken before and is left alone.
 * @param  media  Mounted volume.
 * @return None
 */
static void take_firmware_file(FX_MEDIA *media)
{
  fw_image_header_t header;
  fw_image_header_t best;
  fw_image_header_t stored;
  const char *name = NULL;
  uint32_t count = find_firmware_files(media);
  fw_result_t result;

  (void)memset(&best, 0, sizeof(best));
  if (count == 0U)
  {
    syslog_write(SYSLOG_INFO, "USB: stick mounted, no %s", CFG_FWUP_USB_FILE_NAME);
    return;
  }
  for (uint32_t i = 0U; i < count; i++)
  {
    if (!read_file_header(media, s_names[i], &header))
    {
      syslog_write(SYSLOG_ERROR, "USB: %s is not a valid image", s_names[i]);
    }
    else if ((name == NULL) || (header.fw_version > best.fw_version))
    {
      name = s_names[i];
      best = header;
    }
    else
    {
      /* A file with a higher version was found before. */
    }
  }
  if (name == NULL)
  {
    return;
  }
  if ((fw_store_read_header(CFG_FWSTORE_SLOT_DOWNLOAD, &stored) == FW_OK) &&
      (memcmp(&stored, &best, sizeof(stored)) == 0))
  {
    syslog_write(SYSLOG_INFO, "USB: %s is already stored", name);
    return;
  }
  result = copy_file(media, name);
  if (result != FW_OK)
  {
    syslog_write(SYSLOG_ERROR, "USB: %s rejected: %s", name, fw_result_text(result));
    return;
  }
  syslog_write(SYSLOG_INFO, "USB: %s stored", name);
#if CFG_FWUP_USB_AUTO_INSTALL
  result = fw_update_request_install(CFG_FWSTORE_SLOT_DOWNLOAD);
  if (result != FW_OK)
  {
    syslog_write(SYSLOG_ERROR, "USB: installation not started: %s", fw_result_text(result));
  }
#endif
}

/**
 * @brief  Tell whether a memory stick is mounted.
 * @param  None
 * @return true when a FAT volume is available.
 */
bool usb_msc_mounted(void)
{
  return mounted_media() != NULL;
}

/**
 * @brief  Handle a newly mounted stick. Called every CFG_USB_POLL_PERIOD_MS
 *         from the USB task; blocks while a firmware file is copied.
 * @param  None
 * @return None
 */
void usb_msc_process(void)
{
  FX_MEDIA *media = mounted_media();

  if (media == NULL)
  {
    s_handled = false;
  }
  else if (!s_handled)
  {
    s_handled = true;
    take_firmware_file(media);
  }
  else
  {
    /* Stick already examined. */
  }
}
