/**
 * @file    app_main.h
 * @brief   Entry point of the PDNode-Mini application.
 */

#ifndef APP_MAIN_H
#define APP_MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Start the application: bring up the board support layer, create the
 *         RTOS tasks and start the FreeRTOS scheduler.
 *
 * Called from main() after mx_system_init() succeeded. Does not return.
 *
 * @param  None
 * @return None
 */
void app_main(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_MAIN_H */
