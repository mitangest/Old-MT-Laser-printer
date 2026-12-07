/**
  ******************************************************************************
  * @file    local_keys.h
  * @brief   无 OLED 精简本地 6 路实体按键控制模块
  *          KEY1: 全局急停与三电机锁轴/松轴翻转
  *          KEY2/4/5/6: 八向长按微调（由 motion_manager 电平驱动；GOTO/DEMO 中 K4 可停）
  *          KEY3: 空闲触发 XY 二段精校回零，回零中短按中止
  ******************************************************************************
  */

#ifndef __LOCAL_KEYS_H
#define __LOCAL_KEYS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* 初始化精简本地按键模块 */
void LocalKeys_Init(void);

/* 10 ms 周期消费实体按键事件并路由至统一运动状态机 */
void LocalKeys_Tick(uint32_t now);

#ifdef __cplusplus
}
#endif

#endif /* __LOCAL_KEYS_H */
