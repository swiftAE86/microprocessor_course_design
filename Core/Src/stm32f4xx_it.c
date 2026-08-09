/**
 * stm32f4xx_it.c - 中断服务函数实现
 *
 * TIM2_IRQHandler: 每 1ms 触发, 调用 HAL_TIM_IRQHandler,
 *   HAL 内部自动清除中断标志并调用 HAL_TIM_PeriodElapsedCallback
 *   (该回调在 main.c 中重写, 处理数码管扫描/按键/秒表/时钟)
 *
 * SysTick_Handler: 每 1ms 触发 (由 HAL_Init 配置),
 *   调用 HAL_IncTick() 为 HAL_Delay 提供时基
 */
#include "main.h"
#include "stm32f4xx_it.h"

/* ── TIM2 句柄 (tim.c 中定义, main.c 中启动) ── */
extern TIM_HandleTypeDef htim2;

/* ================================================================
 * 系统异常处理 (Cortex-M4 内核)
 * ================================================================ */
void NMI_Handler(void)           { while(1) {} }  /* 不可屏蔽中断 */
void HardFault_Handler(void)     { while(1) {} }  /* 硬件错误     */
void MemManage_Handler(void)     { while(1) {} }  /* 内存管理错误 */
void BusFault_Handler(void)      { while(1) {} }  /* 总线错误     */
void UsageFault_Handler(void)    { while(1) {} }  /* 用法错误     */
void SVC_Handler(void)           {}                /* 系统服务调用 */
void DebugMon_Handler(void)      {}                /* 调试监控     */
void PendSV_Handler(void)        {}                /* 可挂起系统调用 */

/* ================================================================
 * SysTick_Handler — 系统节拍定时器中断 (每 1ms)
 * HAL 库使用此计数器实现 HAL_Delay() 超时等待
 * ================================================================ */
void SysTick_Handler(void)
{
    HAL_IncTick();  /* 全局 tick 计数器 +1, HAL_GetTick() 即读此值 */
}

/* ================================================================
 * TIM2_IRQHandler — 定时器 2 中断 (每 1ms)
 * HAL_TIM_IRQHandler 自动:
 *   ① 读取并清除 SR 寄存器中的 UIF 更新中断标志
 *   ② 调用 HAL_TIM_PeriodElapsedCallback(&htim2)
 *      (main.c 中重写的回调 → 数码管扫描 + 按键 + 秒表 + 时钟)
 * ================================================================ */
void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim2);
}
