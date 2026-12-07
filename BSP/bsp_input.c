/**
  ******************************************************************************
  * @file    bsp_input.c
  * @brief   X/Y 常闭断线安全限位开关 2ms 快速滤波（TIM6 1ms ISR）
  ******************************************************************************
  */

#include "bsp_input.h"
#include "app_config.h"
#include "tim.h"

static volatile uint8_t s_limit_x_cnt       = 0U;
static volatile uint8_t s_limit_x_triggered = 1U;
static volatile uint8_t s_limit_y_cnt       = 0U;
static volatile uint8_t s_limit_y_triggered = 1U;

static void Limit_Scan1ms(GPIO_TypeDef *port, uint16_t pin,
                          volatile uint8_t *cnt, volatile uint8_t *triggered)
{
    if (HAL_GPIO_ReadPin(port, pin) == LIMIT_TRIG_LEVEL)
    {
        if (*cnt < LIMIT_FILTER_MAX)
        {
            (*cnt)++;
        }
        if (*cnt >= LIMIT_FILTER_MAX)
        {
            *triggered = 1U;
        }
    }
    else
    {
        if (*cnt > 0U)
        {
            (*cnt)--;
        }
        if (*cnt == 0U)
        {
            *triggered = 0U;
        }
    }
}

void BspInput_Init(void)
{
    if (HAL_GPIO_ReadPin(LIMIT_X_GPIO_Port, LIMIT_X_Pin) == LIMIT_TRIG_LEVEL)
    {
        s_limit_x_cnt       = LIMIT_FILTER_MAX;
        s_limit_x_triggered = 1U;
    }
    else
    {
        s_limit_x_cnt       = 0U;
        s_limit_x_triggered = 0U;
    }

    if (HAL_GPIO_ReadPin(LIMIT_Y_GPIO_Port, LIMIT_Y_Pin) == LIMIT_TRIG_LEVEL)
    {
        s_limit_y_cnt       = LIMIT_FILTER_MAX;
        s_limit_y_triggered = 1U;
    }
    else
    {
        s_limit_y_cnt       = 0U;
        s_limit_y_triggered = 0U;
    }
}

void BspInput_StartTimer(void)
{
    __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
    HAL_TIM_Base_Start_IT(&htim6);
}

uint8_t BspInput_IsLimitXTriggered(void)
{
    return s_limit_x_triggered;
}

uint8_t BspInput_IsLimitYTriggered(void)
{
    return s_limit_y_triggered;
}

/* ======================== TIM6 1ms 硬件周期中断 ======================== */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM6)
    {
        return;
    }

    /* X / Y 常闭限位开关 2ms 极速滤波 */
    Limit_Scan1ms(LIMIT_X_GPIO_Port, LIMIT_X_Pin, &s_limit_x_cnt, &s_limit_x_triggered);
    Limit_Scan1ms(LIMIT_Y_GPIO_Port, LIMIT_Y_Pin, &s_limit_y_cnt, &s_limit_y_triggered);
}
