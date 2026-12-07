/***************************************************************************
 * Copyright (c) 2024 Microsoft Corporation
 * Copyright (c) 2026-present Eclipse ThreadX contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/


/**************************************************************************/
/**************************************************************************/
/**                                                                       */
/** FileX Component                                                       */
/**                                                                       */
/**   Directory                                                           */
/**                                                                       */
/**************************************************************************/
/**************************************************************************/

#define FX_SOURCE_CODE


/* Include necessary system files.  */

#include "fx_api.h"
#include "fx_directory.h"


/* DEPRECATION NOTICE
 * fx_directory_long_name_get() is deprecated. Do not use it in new code.
 *
 * WHY: Does not accept a destination buffer length; writes up to FX_MAX_LONG_NAME_LEN bytes regardless of the caller's buffer size, risking a buffer overrun.
 *
 * WHAT TO DO: replace calls with fx_directory_long_name_get_extended(), passing the actual
 * destination buffer size as an additional argument.
 */
#pragma message("fx_directory_long_name_get() is deprecated. " \
                "Use fx_directory_long_name_get_extended() and pass the actual buffer size.")

/**************************************************************************/
/*                                                                        */
/*  FUNCTION                                               RELEASE        */
/*                                                                        */
/*    _fx_directory_long_name_get                         PORTABLE C      */
/*                                                           6.1          */
/*  AUTHOR                                                                */
/*                                                                        */
/*    William E. Lamie, Microsoft Corporation                             */
/*                                                                        */
/*  DESCRIPTION                                                           */
/*                                                                        */
/*    This function gets the long file name via the supplied short file   */
/*    name. If there is no long file name, the short file name will be    */
/*    returned.                                                           */
/*                                                                        */
/*    DEPRECATED. Use fx_directory_long_name_get_extended() instead,      */
/*    passing the actual destination buffer length. It takes no buffer    */
/*    length and writes up to FX_MAX_LONG_NAME_LEN bytes whatever the size*/
/*    of the caller's buffer, risking an overrun.                         */
/*                                                                        */
/*  INPUT                                                                 */
/*                                                                        */
/*    media_ptr                             Media control block pointer   */
/*    short_file_name                       Pointer to short (8.3) name   */
/*    long_file_name                        Pointer to long (max 255) name*/
/*                                                                        */
/*  OUTPUT                                                                */
/*                                                                        */
/*    return status                                                       */
/*                                                                        */
/*  CALLS                                                                 */
/*                                                                        */
/*    _fx_directory_long_name_get_extended  Actual long name get service  */
/*                                                                        */
/*  CALLED BY                                                             */
/*                                                                        */
/*    Application Code                                                    */
/*                                                                        */
/**************************************************************************/
UINT  _fx_directory_long_name_get(FX_MEDIA *media_ptr, CHAR *short_file_name, CHAR *long_file_name)
{

    /* Call the extended version with maximum long name length.  */
    return(_fx_directory_long_name_get_extended(media_ptr, short_file_name, long_file_name, FX_MAX_LONG_NAME_LEN));
}

