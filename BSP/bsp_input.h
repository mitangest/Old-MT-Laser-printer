/**
  ******************************************************************************
  * @file    bsp_input.h
  * @brief   X/Y 常闭断线安全机械限位开关 TIM6 1ms 定时采样与 2ms 滤波驱动
  ******************************************************************************
  */

#ifndef __BSP_INPUT_H
#define __BSP_INPUT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* 读取 X/Y 限位初始电平并初始化滤波器 */
void BspInput_Init(void);

/* 启动 TIM6 1ms 周期中断 */
void BspInput_StartTimer(void);

/* 查询 X / Y 限位开关滤波后的触发状态 (1=撞到或断线保护, 0=正常) */
uint8_t BspInput_IsLimitXTriggered(void);
uint8_t BspInput_IsLimitYTriggered(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_INPUT_H */
