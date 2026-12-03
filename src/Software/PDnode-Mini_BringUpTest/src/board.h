/**
 * @file    board.h
 * @brief   PDnode-Mini board bring-up: clocks, control GPIOs, timebase.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32_hal.h"

typedef struct
{
  hal_gpio_t      port;
  uint32_t        pin;
  hal_gpio_af_t   af;
  hal_gpio_pull_t pull;
} board_af_pin_t;

typedef struct
{
  hal_gpio_t    port;
  uint32_t      pin;
  hal_gpio_af_t af;
} board_af_pin_nopull_t;

bool board_init(void);

void board_gpio_output(hal_gpio_t port, uint32_t pin, uint32_t level);
void board_gpio_input(hal_gpio_t port, uint32_t pin, hal_gpio_pull_t pull);
void board_gpio_af(hal_gpio_t port, uint32_t pin, hal_gpio_af_t af, hal_gpio_output_t otype,
                   hal_gpio_pull_t pull, hal_gpio_speed_freq_t speed);
void board_gpio_write(hal_gpio_t port, uint32_t pin, uint32_t level);

/* Pulse a reset line: drive active level for pulse_ms, release, wait recovery_ms. */
void board_reset_pulse(hal_gpio_t port, uint32_t pin, uint32_t active_level, uint32_t pulse_ms,
                       uint32_t recovery_ms);

bool board_usb_host_attached(void);

#endif /* BOARD_H */
