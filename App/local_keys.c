/**
  ******************************************************************************
  * @file    local_keys.c
  * @brief   无 OLED 精简本地 6 路实体按键事件路由实现
  ******************************************************************************
  */

#include "local_keys.h"
#include "app_types.h"
#include "bsp_input.h"
#include "motion_manager.h"

void LocalKeys_Init(void)
{
    /* 按键硬件采样与消抖由 BSP/bsp_input.c (TIM6 1ms ISR) 统一驱动 */
}

void LocalKeys_Tick(uint32_t now)
{
    /* KEY1 (PA6)：最高优先级——全局急停并翻转三电机锁轴/松轴 */
    if (BspInput_ConsumeKeyEvent(BSP_KEY_1) != 0U)
    {
        MotionCmd_t cmd = { .type = MOTION_CMD_ENABLE_TOGGLE };
        (void)Motion_DispatchCmd(&cmd, now);
    }

    MotionSnapshot_t snap;
    Motion_GetSnapshot(&snap);

    /* KEY3 (PB1)：空闲时启动 XY 双轴回零，回零运行中短按立即中止 */
    if (BspInput_ConsumeKeyEvent(BSP_KEY_3) != 0U)
    {
        Motion_MarkUserInteracted();
        MotionCmd_t cmd = {0};
        if (snap.mode == MOTION_MODE_HOMING)
        {
            cmd.type = MOTION_CMD_HOME_ABORT;
            (void)Motion_DispatchCmd(&cmd, now);
        }
        else if (snap.mode == MOTION_MODE_IDLE)
        {
            cmd.type     = MOTION_CMD_HOME_START;
            cmd.param_u8 = 2U; /* XY 双轴连校 */
            (void)Motion_DispatchCmd(&cmd, now);
        }
        else
        {
            /* 若正在 GOTO 或 DEMO，先停止当前运动再允许回零 */
            cmd.type = MOTION_CMD_STOP_ALL;
            (void)Motion_DispatchCmd(&cmd, now);
        }
    }

    /* KEY2/4/5/6：空闲/JOG 态方向长按由 motion_manager 电平读取；
     * 若当前处于 GOTO 或 DEMO，按 KEY4 可一键平滑中止 */
    uint8_t k2 = BspInput_ConsumeKeyEvent(BSP_KEY_2);
    uint8_t k4 = BspInput_ConsumeKeyEvent(BSP_KEY_4);
    uint8_t k5 = BspInput_ConsumeKeyEvent(BSP_KEY_5);
    uint8_t k6 = BspInput_ConsumeKeyEvent(BSP_KEY_6);

    if (k4 != 0U)
    {
        if (snap.goto_active != 0U)
        {
            MotionCmd_t cmd = { .type = MOTION_CMD_GOTO_STOP };
            (void)Motion_DispatchCmd(&cmd, now);
        }
        else if ((snap.demo_phase != DEMO_IDLE) && (snap.demo_phase != DEMO_RAMP_OUT))
        {
            MotionCmd_t cmd = { .type = MOTION_CMD_DEMO_STOP };
            (void)Motion_DispatchCmd(&cmd, now);
            Motion_SetWaitRelease();
        }
        else
        {
            Motion_MarkUserInteracted();
        }
    }
    else if ((k2 | k5 | k6) != 0U)
    {
        Motion_MarkUserInteracted();
    }
}
