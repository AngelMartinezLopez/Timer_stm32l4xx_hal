# STM32 Periodic Timer Module

A lightweight STM32 HAL-based module for generating periodic hardware
timer interrupts without using STM32CubeMX.

The module configures a timer peripheral in software, generates periodic
interrupts, and exposes a simple polling interface to the application.
It does not depend on an application scheduler or an RTOS.

> **Current implementation:** TIM2, APB1 timer clock, 10 kHz counter
> frequency and 10 ms interrupt period. Check the configuration macros
> and target STM32 reference manual before using it on another STM32
> family.

## Features

-   Configures TIM2 directly through STM32 HAL.
-   Calculates the timer prescaler from the current APB1 clock.
-   Configures and enables the TIM2 NVIC interrupt.
-   Provides `Init`, `Start`, `Stop` and event polling functions.
-   Does not require CubeMX-generated timer configuration.
-   Does not depend on a scheduler or RTOS.
-   Uses a pending-event flag rather than executing application work
    inside the interrupt callback.

## Repository contents

Add the module source and header files to your STM32 project:

``` text
timer/
├── timer.c
└── timer.h
```

The exact folder structure is not important, provided that `timer.c` is
compiled and the directory containing `timer.h` is included in the
compiler include paths.

## Configuration

The current configuration is defined in `timer.h`:

``` c
#define TIMER_COUNTER_FREQ_HZ    10000U
#define TIMER_PERIOD_MS          10U
#define TIMER_IRQ_PRIORITY       5U
```

  ----------------------------------------------------------------------------
  Parameter                 Meaning                              Current value
  ------------------------- --------------------- ----------------------------
  `TIMER_COUNTER_FREQ_HZ`   Timer counter                               10 kHz
                            frequency after the   
                            prescaler             

  `TIMER_PERIOD_MS`         Update interrupt                             10 ms
                            period                

  `TIMER_IRQ_PRIORITY`      NVIC priority                                    5
                            assigned to TIM2      
  ----------------------------------------------------------------------------

With these values, the timer counts at 10 kHz and generates an update
event every 10 ms (100 Hz).

The timer clock is derived from the APB1 peripheral clock. On STM32
families using the conventional APB timer-clock rule, the timer clock is
equal to PCLK1 when the APB1 prescaler is 1, and twice PCLK1 when the
APB1 prescaler is greater than 1. Check the reference manual for the
target MCU because timer-clock options can differ between STM32
families.

## Integration into an STM32 project

### 1. Enable the HAL TIM module

Open the project's `stm32xxxx_hal_conf.h` file and make sure the timer
HAL module is enabled:

``` c
#define HAL_TIM_MODULE_ENABLED
```

This enables the general-purpose timer HAL driver. It is not a separate
TIM2-specific switch.

### 2. Include the HAL timer source in the build

Make sure the project compiles the appropriate HAL timer source file,
typically:

``` text
stm32xxxx_hal_tim.c
```

The exact filename depends on the STM32 family and HAL package version.
Also ensure that the required HAL core and RCC sources are included in
the project.

### 3. Add the module files

Add `timer.c` to the project build and make `timer.h` available through
the compiler include path.

The module uses the STM32 HAL. It does not need CubeMX to configure
TIM2, but the project still needs a valid startup file, system
initialization and HAL configuration for the selected MCU.

### 4. Check the interrupt vector

The module provides the TIM2 interrupt handler:

``` c
void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim2);
}
```

The startup file for the selected MCU must contain the TIM2 interrupt
vector. Do not define a second `TIM2_IRQHandler()` elsewhere in the
application, or the project will have a duplicate interrupt-handler
definition.

The module also implements `HAL_TIM_PeriodElapsedCallback()`. HAL
provides this callback as a global function. If another module in the
application also needs timer period-elapsed callbacks, dispatch the
relevant timer handles from one shared callback implementation rather
than defining the callback more than once.

### 5. Initialize the system clock before the timer

Call `Timer_Init()` only after the system clock and APB1 prescaler have
been configured. The module reads the current APB1 clock to calculate
the timer prescaler.

## Public API

Include the module header:

``` c
#include "timer.h"
```

### `Timer_Init()`

Configures TIM2, calculates its prescaler from the current APB1 clock,
initializes the HAL timer handle and configures the NVIC interrupt.

Call once after system clock initialization.

Returns `HAL_OK` on success or an error status if initialization fails.

### `Timer_Start()`

Starts TIM2 with update interrupts enabled.

Call after a successful `Timer_Init()`.

### `Timer_Stop()`

Stops TIM2 and disables timer update interrupt generation through the
HAL stop function. The NVIC priority and enable configuration are not
necessarily removed.

### `Timer_GetState()`

Checks whether a timer event is pending.

-   Returns `true` when an event is pending and consumes that event by
    clearing the flag.
-   Returns `false` when no event is pending.

The event flag is shared between the TIM2 interrupt callback and
application code. The implementation uses a short critical section when
consuming a pending event and restores the previous PRIMASK state.

**Event semantics:** this is a one-bit pending flag, not an event
counter. If several timer interrupts occur before the application
consumes the flag, they are coalesced into one pending event. The
application is notified that at least one event occurred, but it does
not learn how many occurred.

## Example: `main.c`

The following example initializes the HAL, configures the system clock,
initializes the timer module and polls for timer events in the main
loop.

Replace `SystemClock_Config()` with the clock configuration function
used by your project. The implementation below assumes that the timer
module's configuration is suitable for the target MCU.

``` c
#include "main.h"
#include "timer.h"
#include <stdbool.h>

/* Application-specific functions */
static void SystemClock_Config(void);
static void Application_ProcessPeriodicEvent(void);

int main(void)
{
    HAL_Init();

    /*
     * Configure the system clock before initializing the timer.
     * Timer_Init() uses the current APB1 clock to calculate the prescaler.
     */
    SystemClock_Config();

    /*
     * Initialize TIM2 and its interrupt.
     */
    if (Timer_Init() != HAL_OK)
    {
        Error_Handler();
    }

    /*
     * Start periodic timer interrupts.
     */
    if (Timer_Start() != HAL_OK)
    {
        Error_Handler();
    }

    while (1)
    {
        /*
         * Poll the timer event flag.
         * Timer_GetState() consumes the pending event when it returns true.
         */
        if (Timer_GetState())
        {
            Application_ProcessPeriodicEvent();
        }

        /*
         * Other non-blocking application tasks can run here.
         */
    }
}

static void Application_ProcessPeriodicEvent(void)
{
    /*
     * Put the application work associated with the periodic event here.
     *
     * Example:
     *     Sensor_ReadData();
     *     Telemetry_SendData();
     *
     * Keep this work outside the interrupt callback.
     */
}

static void SystemClock_Config(void)
{
    /*
     * Use the clock configuration for your target STM32.
     * This function is normally provided by the application.
     */
}
```

`Error_Handler()` is commonly provided by the STM32 application
template. If it is not present in your project, provide an
application-specific error handler.

## Execution model

The module separates interrupt-time work from application-time work:

``` text
                 TIM2 hardware update
                          |
                          v
                   TIM2_IRQHandler()
                          |
                          v
                 HAL_TIM_IRQHandler()
                          |
                          v
            HAL_TIM_PeriodElapsedCallback()
                          |
                          v
              Set pending event flag
                          |
                          v
                Return from interrupt
                          |
                          |
              Main loop / scheduler
                          |
                          v
                  Timer_GetState()
                          |
                +---------+---------+
                |                   |
             No event           Event pending
                |                   |
                v                   v
           Return false       Clear event flag
                                    |
                                    v
                                Return true
                                    |
                                    v
                         Application processes event
```

The interrupt callback only sets the pending flag. Sensor acquisition,
communication, logging and other application operations should be
performed by the main loop or an application task, not inside the timer
interrupt callback.

## Important considerations

-   **Timer ownership:** this implementation reserves TIM2. Do not use
    TIM2 for another purpose while this module owns it.
-   **Clock configuration:** changing the system clock or APB1 prescaler
    after `Timer_Init()` can invalidate the calculated timer timing.
    Reinitialize the timer after changing the clock configuration.
-   **Interrupt priority:** select `TIMER_IRQ_PRIORITY` according to the
    application's interrupt-priority scheme. If using FreeRTOS, follow
    the RTOS port's interrupt-priority rules.
-   **Event coalescing:** the pending flag does not count missed
    periods. If every elapsed period must be accounted for, use a
    counter or another event-queue mechanism and define its overflow
    behavior.
-   **Processing time:** if application processing takes longer than the
    timer period, multiple timer interrupts can occur while one event
    remains pending. They will be represented by one pending event.
-   **HAL callback ownership:** `HAL_TIM_PeriodElapsedCallback()` is a
    global HAL callback. Integrate other timer users into the same
    callback dispatcher.
-   **Family compatibility:** verify the timer instance, IRQ name, APB
    clock calculation and HAL definitions against the reference manual
    and HAL package for the target STM32.
-   **Interrupt masking:** the event-consumption code uses PRIMASK to
    protect the read-and-clear operation and restores the previous
    PRIMASK value. PRIMASK does not mask NMI or HardFault.

## License

Choose and add a license before redistributing this repository. If the
repository is intended for personal use, a public repository without a
license does not automatically grant others permission to reuse, modify
or redistribute its contents.
