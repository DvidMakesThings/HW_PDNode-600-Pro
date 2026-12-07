/**
 * @file    web_assets.h
 * @brief   Files of the web interface, embedded in the firmware.
 *
 * The content is generated at configure time from firmware/web/ by
 * firmware/cmake/firmware.cmake. Every file is stored gzip-compressed and is
 * delivered in this form ("Content-Encoding: gzip").
 */

#ifndef WEB_ASSETS_H
#define WEB_ASSETS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** One file of the web interface. */
typedef struct
{
  const char *path;      /**< Path in the request, for example "/app.js". */
  const char *type;      /**< Value of the Content-Type header. */
  const uint8_t *data;   /**< Content, gzip-compressed. */
  size_t size;           /**< Size of the content in bytes. */
  bool versioned;        /**< The page addresses the file with the tag in the URL; a browser may keep it. */
} web_asset_t;

/** Tag of the present set of files: it changes whenever a file changes. */
extern const char g_web_assets_tag[];

/**
 * @brief  Find a file of the web interface.
 * @param  path  Path of the request without the query; "/index.html" is the same file as "/".
 * @return The file, or NULL when no file has this path.
 */
const web_asset_t *web_asset_find(const char *path);

#ifdef __cplusplus
}
#endif

#endif /* WEB_ASSETS_H */
