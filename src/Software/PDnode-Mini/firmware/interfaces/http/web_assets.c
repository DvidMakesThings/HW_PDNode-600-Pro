/**
 * @file    web_assets.c
 * @brief   Files of the web interface, embedded in the firmware.
 *
 * The included files hold the bytes of the gzip-compressed files of
 * firmware/web/. firmware/cmake/firmware.cmake writes them into the build
 * directory.
 */

#include "web_assets.h"

#include <string.h>

static const uint8_t s_index_html[] = {
#include "web_index_html.inc"
};

static const uint8_t s_app_css[] = {
#include "web_app_css.inc"
};

static const uint8_t s_app_js[] = {
#include "web_app_js.inc"
};

static const uint8_t s_dashboard_js[] = {
#include "web_dashboard_js.inc"
};

static const uint8_t s_ports_js[] = {
#include "web_ports_js.inc"
};

static const uint8_t s_system_js[] = {
#include "web_system_js.inc"
};

static const uint8_t s_maintenance_js[] = {
#include "web_maintenance_js.inc"
};

static const uint8_t s_diagnostics_js[] = {
#include "web_diagnostics_js.inc"
};

static const uint8_t s_advanced_js[] = {
#include "web_advanced_js.inc"
};

const char g_web_assets_tag[] =
#include "web_tag.inc"
;

/** Content type of the script files. */
#define TYPE_JS "text/javascript; charset=utf-8"

static const web_asset_t s_assets[] = {
  { "/",               "text/html; charset=utf-8", s_index_html,     sizeof(s_index_html),     false },
  { "/app.css",        "text/css; charset=utf-8",  s_app_css,        sizeof(s_app_css),        true  },
  { "/app.js",         TYPE_JS,                    s_app_js,         sizeof(s_app_js),         true  },
  { "/dashboard.js",   TYPE_JS,                    s_dashboard_js,   sizeof(s_dashboard_js),   true  },
  { "/ports.js",       TYPE_JS,                    s_ports_js,       sizeof(s_ports_js),       true  },
  { "/system.js",      TYPE_JS,                    s_system_js,      sizeof(s_system_js),      true  },
  { "/maintenance.js", TYPE_JS,                    s_maintenance_js, sizeof(s_maintenance_js), true  },
  { "/diagnostics.js", TYPE_JS,                    s_diagnostics_js, sizeof(s_diagnostics_js), true  },
  { "/advanced.js",    TYPE_JS,                    s_advanced_js,    sizeof(s_advanced_js),    true  },
};

/**
 * @brief  Find a file of the web interface.
 * @param  path  Path of the request without the query; "/index.html" is the same file as "/".
 * @return The file, or NULL when no file has this path.
 */
const web_asset_t *web_asset_find(const char *path)
{
  if (strcmp(path, "/index.html") == 0)
  {
    return &s_assets[0];
  }
  for (size_t i = 0U; i < (sizeof(s_assets) / sizeof(s_assets[0])); i++)
  {
    if (strcmp(path, s_assets[i].path) == 0)
    {
      return &s_assets[i];
    }
  }
  return NULL;
}
