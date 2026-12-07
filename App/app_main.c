/**
  ******************************************************************************
  * @file    app_main.c
  * @brief   应用顶层装配、模块依赖注入与 6 路周期任务注册（无 OLED 精简版）
  ******************************************************************************
  */

#include "app_main.h"
#include "app_config.h"
#include "bsp_input.h"
#include "bsp_led.h"
#include "bsp_uart_bus.h"
#include "emm42_ctrl.h"
#include "emm42_motor.h"
#include "esp_link.h"
#include "local_keys.h"
#include "motion_manager.h"
#include "scheduler.h"
#include "telemetry.h"

/* ======================== TIM6 按键 ISR 即时回调 ======================== */

static void OnHardwareKeyPressed(uint8_t key_num_1based)
{
    (void)key_num_1based;
    BspLed_Toggle();
    Telemetry_RequestUrgent();
}

/* ======================== 6 个分层调度任务体 ======================== */

/* 任务 1 (0ms 实时轮询)：排空三路电机应答帧 + ESP32 下行文本指令 */
static void Task_CommRxPoll(uint32_t now)
{
    Emm42Motor_ProcessAllRx(now);
    EspLink_ProcessRx(now);
}

/* 任务 2 (1ms 高频安全)：回零限位响应、长按/GOTO/演示/点动防撞急停、急停重锚定 */
static void Task_MotionSafety(uint32_t now)
{
    Motion_SafetyTick(now);
}

/* 任务 3 (10ms 运动控制)：本地/远程八向与360°摇杆、Z轴100Hz角度环、GOTO与图形插补 */
static void Task_MotionControl(uint32_t now)
{
    Motion_ControlTick(now);
}

/* 任务 4 (500ms 保活维护)：未就绪电机 0x42 真实细分自动重试 */
static void Task_KeepAlive(uint32_t now)
{
    Motion_KeepAliveTick(now);
}

/* 任务 5 (25ms 节流遥测)：ESP32 实时坐标/速度/按键异步非阻塞上报 */
static void Task_Telemetry(uint32_t now)
{
    Telemetry_Tick(now);
}

/* 任务 6 (10ms 本地按键)：KEY1 急停/锁轴切换、KEY3 回零启停、KEY4 中止定位/演示 */
static void Task_LocalKeys(uint32_t now)
{
    LocalKeys_Tick(now);
}

/* ======================== 顶层初始化与主循环 ======================== */

void App_Init(void)
{
    /* 1. 板级硬件与串口 DMA 总线初始化 */
    BspLed_Init();
    BspUart_Init();
    Emm42Motor_InitAll();
    BspLed_BootSelfTest();

    /* 2. 按键、限位初值与 ISR 通知钩子 */
    BspInput_Init();
    BspInput_SetKeyNotifyCallback(OnHardwareKeyPressed);
    LocalKeys_Init();

    /* 3. 初始化 ESP32 文本通信协议与遥测模块 */
    EspLink_Init();
    Telemetry_Init();

    /* 4. 初始化统一运动状态机仲裁器并注入事件/遥测钩子 */
    MotionHooks_t motion_hooks = {
        .notify_event  = EspLink_SendEvent,
        .notify_urgent = Telemetry_RequestUrgent
    };
    Motion_Init(&motion_hooks);

    /* 5. 预读三路电机真实细分配置 */
    (void)Emm42Motor_ReadConfig(MOTOR_1);
    (void)Emm42Motor_ReadConfig(MOTOR_2);
    (void)Emm42Motor_ReadConfig(MOTOR_3);
    HAL_Delay(15U);
    Emm42Motor_ProcessAllRx(HAL_GetTick());

    /* 6. 启动上电自动 XY 双轴精校并向 ESP32 上报 App 就绪事件 */
    Motion_StartBootHoming(HAL_GetTick());
    EspLink_SendEvent("BOOT", "APP_READY,VER=" APP_FW_VERSION_STR);

    /* 7. 初始化调度器并按分层频率注册 6 项协作式任务 */
    Scheduler_Init();
    (void)Scheduler_Register("rx_poll",    Task_CommRxPoll,    0U);
    (void)Scheduler_Register("safety",     Task_MotionSafety,  1U);
    (void)Scheduler_Register("motion",     Task_MotionControl, 10U);
    (void)Scheduler_Register("keepalive",  Task_KeepAlive,     500U);
    (void)Scheduler_Register("telemetry",  Task_Telemetry,     25U);
    (void)Scheduler_Register("local_keys", Task_LocalKeys,     10U);

    /* 8. 启动 TIM6 1ms 按键消抖与限位滤波中断 */
    BspInput_StartTimer();
}

void App_Loop(void)
{
    Scheduler_RunOnce();
}

/* ======================== 兼容旧版 main.c 入口 ======================== */

void Emm42_Init(void)
{
    App_Init();
}

void Emm42_Process(void)
{
    App_Loop();
}
