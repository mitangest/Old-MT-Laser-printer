/**
  ******************************************************************************
  * @file    boot_it.c
  * @brief   Bootloader 中断服务程序（SysTick、USART2 与 USB_OTG_FS）
  ******************************************************************************
  */

#include "boot_uart.h"
#include "boot_usb.h"
#include "stm32f4xx_hal.h"

void NMI_Handler(void)          { while (1) {} }
void HardFault_Handler(void)    { NVIC_SystemReset(); while (1) {} }
void MemManage_Handler(void)    { NVIC_SystemReset(); while (1) {} }
void BusFault_Handler(void)     { NVIC_SystemReset(); while (1) {} }
void UsageFault_Handler(void)   { NVIC_SystemReset(); while (1) {} }
void SVC_Handler(void)          {}
void DebugMon_Handler(void)     {}
void PendSV_Handler(void)       {}

void SysTick_Handler(void)
{
    HAL_IncTick();
}

void USART2_IRQHandler(void)
{
    BootUart_IRQHandler();
}

void OTG_FS_IRQHandler(void)
{
    BootUsb_IRQHandler();
}
