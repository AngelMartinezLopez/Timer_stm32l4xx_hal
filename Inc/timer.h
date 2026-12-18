/**
 ******************************************************************************
 * @file        timer.h
 * @brief       Hardware timer module for periodic interrupt generation.
 *
 * @details
 * This module provides a simple interface to configure and control a
 * hardware timer using the STM32 HAL library.
 *
 * It generates periodic interrupts at a configurable interval and exposes
 * a software event flag that can be polled by the main application.
 *
 * The module is independent of any application scheduler or RTOS.
 *
 * ---------------------------------------------------------------------------
 * INTEGRATION REQUIREMENTS
 * ---------------------------------------------------------------------------
 *
 * 1. HAL CONFIGURATION
 *    Enable the corresponding timer module in stm32l4xx_hal_conf.h.
 *
 *    For TIM2, make sure the following module is enabled:
 *
 *        #define HAL_TIM_MODULE_ENABLED
 *
 *    Note: HAL_TIM_MODULE_ENABLED enables the general timer HAL driver.
 *    The corresponding HAL source file (stm32xxxx_hal_tim.c) must also
 *    be included in the project build.
 *
 * 2. INTERRUPT HANDLER
 *    The TIM2 interrupt handler is implemented internally by this module.
 *    Do not implement another TIM2_IRQHandler() in the application.
 *
 *    Make sure the startup file contains the correct TIM2 interrupt vector.
 *
 * 3. CLOCK CONFIGURATION
 *    The timer clock is obtained from the APB1 peripheral clock.
 *    The module calculates the timer prescaler automatically.
 *
 *    The system clock and APB1 clock configuration must be initialized
 *    before calling Timer_Init().
 *
 * 4. APPLICATION INTEGRATION
 *    Call Timer_Init() once during application initialization.
 *    Call Timer_Start() to enable periodic interrupt generation.
 *    Poll Timer_GetState() from the main loop or an application scheduler
 *    to detect and consume pending timer events.
 *
 * ---------------------------------------------------------------------------
 * EVENT BEHAVIOR
 * ---------------------------------------------------------------------------
 *
 * The timer interrupt sets a software event flag.
 *
 * Timer_GetState() returns true when an event is pending and clears the flag
 * after reading it. Otherwise, it returns false.
 *
 * Multiple interrupts occurring before the event is consumed are merged
 * into a single pending event. This module does not maintain an event count.
 *
 * ---------------------------------------------------------------------------
 * CONFIGURATION
 * ---------------------------------------------------------------------------
 *
 * Timer parameters are defined in the corresponding timer configuration
 * header. They include:
 *
 *    TIMER_COUNTER_FREQ_HZ  - Timer counter frequency.
 *    TIMER_PERIOD_MS        - Interrupt period in milliseconds.
 *    TIMER_IRQ_PRIORITY     - NVIC interrupt priority.
 *
 * The selected timer peripheral must be available and not used by another
 * application module.
 *
 ******************************************************************************
 */

#ifndef TIMER_H
#define TIMER_H

#include "stm32l4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

/* Timer configuration */
#define TIMER_COUNTER_FREQ_HZ    10000U
#define TIMER_PERIOD_MS          10U
#define TIMER_IRQ_PRIORITY       5U

/**
 * @brief Initialize the hardware timer.
 *
 * Configures the timer peripheral, calculates the prescaler from the
 * current APB1 clock configuration and initializes the NVIC interrupt.
 *
 * The system clock configuration must be completed before calling this
 * function.
 *
 * @return HAL_OK if initialization succeeds, HAL_ERROR otherwise.
 */
HAL_StatusTypeDef Timer_Init(void);

/**
 * @brief Start periodic timer interrupts.
 *
 * Starts the hardware timer with update interrupts enabled.
 * Timer_Init() must be called successfully before using this function.
 *
 * @return HAL_OK if the timer starts successfully, HAL_ERROR otherwise.
 */
HAL_StatusTypeDef Timer_Start(void);

/**
 * @brief Stop periodic timer interrupts.
 *
 * Stops the hardware timer and disables its update interrupt generation.
 * The NVIC interrupt configuration remains unchanged.
 *
 * @return HAL_OK if the timer stops successfully, HAL_ERROR otherwise.
 */
HAL_StatusTypeDef Timer_Stop(void);

/**
 * @brief Check and consume a pending timer event.
 *
 * Returns true if a timer event has occurred since the previous successful
 * event read. The pending event flag is cleared when consumed.
 *
 * This function can be called from the main loop or an application scheduler.
 *
 * Multiple timer interrupts occurring before the event is consumed are
 * represented by a single pending event.
 *
 * @return true if an event was pending, false otherwise.
 */
bool Timer_GetState(void);

#endif /* TIMER_H */
