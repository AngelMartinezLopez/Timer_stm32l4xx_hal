/*
 * timer.c
 *
 *  Created on: 15 dic 2026
 *      Author: amart
 */


#include "timer.h"

/* Timer handle */
static TIM_HandleTypeDef htim2;

static volatile bool timer_event_sensor_acquisition = false;

/**
 * @brief Initialize TIM2 for periodic interrupts.
 *
 * Timer frequency is calculated from APB1 clock.
 * Counter frequency: 10 kHz.
 * Update frequency: 100 Hz.
 */
HAL_StatusTypeDef Timer_Init(void)
{
    uint32_t pclk1_freq;
    uint32_t timer_clock;
    uint32_t prescaler;

    /* Enable TIM2 peripheral clock */
    __HAL_RCC_TIM2_CLK_ENABLE();

    /* Obtain APB1 peripheral clock */
    pclk1_freq = HAL_RCC_GetPCLK1Freq();

    /* Calculate actual TIM2 input clock */
    if ((RCC->CFGR & RCC_CFGR_PPRE1) == 0U)
    {
        timer_clock = pclk1_freq;
    }
    else
    {
        timer_clock = pclk1_freq * 2U;
    }

    /* Check timer clock divisibility */
    if ((timer_clock == 0U) ||
        ((timer_clock % TIMER_COUNTER_FREQ_HZ) != 0U))
    {
        return HAL_ERROR;
    }

    prescaler = (timer_clock / TIMER_COUNTER_FREQ_HZ) - 1U;

    if (prescaler > 0xFFFFU)
    {
        return HAL_ERROR;
    }

    /* TIM2 configuration */
    htim2.Instance = TIM2;

    htim2.Init.Prescaler = prescaler;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period =
        (TIMER_COUNTER_FREQ_HZ * TIMER_PERIOD_MS / 1000U) - 1U;

    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Configure TIM2 interrupt */
    HAL_NVIC_SetPriority(TIM2_IRQn, TIMER_IRQ_PRIORITY, 0U);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    return HAL_OK;
}


/**
 * @brief Start TIM2 with interrupt enabled.
 */
HAL_StatusTypeDef Timer_Start(void)
{
    return HAL_TIM_Base_Start_IT(&htim2);
}


/**
 * @brief Stop TIM2.
 */
HAL_StatusTypeDef Timer_Stop(void)
{
    return HAL_TIM_Base_Stop_IT(&htim2);
}


/**
 * @brief TIM2 interrupt handler.
 */
void TIM2_IRQHandler(void) {
	HAL_TIM_IRQHandler(&htim2);
}

/**
 * @brief Public API for event timer state
 */
bool TIM2_GetState(void) {
	bool event = false;

	if (timer_event_sensor_acquisition) {
		uint32_t primask = __get_PRIMASK();
		__disable_irq();
		event = timer_event_sensor_acquisition;
		timer_event_sensor_acquisition = false;
		__set_PRIMASK(primask);
	}
	return event;
}

/**
 * @brief HAL timer period elapsed callback.
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
    	timer_event_sensor_acquisition = true;
    }
}
