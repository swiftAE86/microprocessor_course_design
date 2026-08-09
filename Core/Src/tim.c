/**
 * tim.c - 定时器配置 (CubeMX 生成, 已添加注释)
 *
 * TIM2: 系统时基定时器
 *   输入时钟 = APB1 × 2 = 96MHz (APB1 预分频 = /2, 定时器时钟自动倍频)
 *   定时频率 = 96MHz / (PSC+1) / (ARR+1) = 96,000,000 / 9600 / 10 = 1000 Hz
 *   中断间隔 = 1ms
 *   用途: 数码管动态扫描 / 按键 10ms 消抖 / 秒表 10ms 走时 / 每秒 clock_tick()
 *
 * TIM3: 备用定时器 (当前仅初始化, 未启动)
 *   可复用于 PWM 输出、输入捕获等功能
 */
#include "tim.h"

/* ── HAL 定时器句柄 (全局, 供 main.c 和 stm32f4xx_it.c 引用) ── */
TIM_HandleTypeDef htim2;  /* 1ms 系统时基   */
TIM_HandleTypeDef htim3;  /* 备用定时器     */

/* ================================================================
 * MX_TIM2_Init — 配置 TIM2 为 1kHz 时基
 * PSC=9599: 将 96MHz 预分频为 96M/9600 = 10kHz
 * ARR=9:   10kHz / 10 = 1kHz (周期 1ms)
 * 向上计数模式, 不使用时钟分频
 * ================================================================ */
void MX_TIM2_Init(void)
{
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};

    htim2.Instance = TIM2;                       /* 选择 TIM2 外设               */
    htim2.Init.Prescaler = 9599;                 /* 预分频: 96M/(9599+1)=10kHz  */
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP; /* 向上计数                     */
    htim2.Init.Period = 9;                       /* 自动重载: 10kHz/10=1kHz     */
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1; /* 输入时钟不分频        */
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim2) != HAL_OK)     /* 调用 HAL 底层初始化          */
        Error_Handler();                         /* (会触发 HAL_TIM_Base_MspInit) */

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;  /* 内部时钟源   */
    if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
        Error_Handler();

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;        /* 主模式: 复位 */
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE; /* 从模式: 禁用 */
    if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
        Error_Handler();
}

/* ================================================================
 * MX_TIM3_Init — 配置 TIM3 (备用, 当前仅初始化)
 * PSC=9599, ARR=65535, 周期约 6.55 秒
 * ================================================================ */
void MX_TIM3_Init(void)
{
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};

    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 9599;
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = 65535;
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
        Error_Handler();

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
        Error_Handler();

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
        Error_Handler();
}

/* ================================================================
 * HAL_TIM_Base_MspInit — 定时器底层硬件初始化 (HAL 回调)
 * 由 HAL_TIM_Base_Init() 自动调用
 * 负责: 使能定时器时钟、配置 NVIC 中断优先级
 * ================================================================ */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef* tim_baseHandle)
{
    if (tim_baseHandle->Instance == TIM2) {
        /* ── TIM2 时钟使能 ── */
        __HAL_RCC_TIM2_CLK_ENABLE();

        /* ── TIM2 中断配置: 抢占优先级 0, 子优先级 0 (最高优先级) ── */
        HAL_NVIC_SetPriority(TIM2_IRQn, 0, 0);
        HAL_NVIC_EnableIRQ(TIM2_IRQn);       /* 使能 NVIC 中的 TIM2 中断 */
    }
    else if (tim_baseHandle->Instance == TIM3) {
        /* ── TIM3 时钟使能 (备用) ── */
        __HAL_RCC_TIM3_CLK_ENABLE();
        /* TIM3 中断当前未使能, 仅初始化定时器本身 */
    }
}

/* ================================================================
 * HAL_TIM_Base_MspDeInit — 定时器硬件反初始化 (HAL 回调)
 * 关闭定时器时钟、禁用 NVIC 中断
 * ================================================================ */
void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef* tim_baseHandle)
{
    if (tim_baseHandle->Instance == TIM2) {
        __HAL_RCC_TIM2_CLK_DISABLE();
        HAL_NVIC_DisableIRQ(TIM2_IRQn);
    }
    else if (tim_baseHandle->Instance == TIM3) {
        __HAL_RCC_TIM3_CLK_DISABLE();
    }
}
