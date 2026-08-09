/**
 * tim.h - 定时器接口
 *
 * TIM2: 系统时基, 1ms 中断
 *   时钟源: APB1 × 2 = 96MHz (APB1 预分频≠1 时自动倍频)
 *   参数:   PSC=9599, ARR=9
 *   频率:   96MHz / (9599+1) / (9+1) = 1000 Hz
 *   用途:   数码管扫描 / 按键消抖 / 秒表走时 / 时钟秒计数
 *
 * TIM3: 备用定时器 (当前未使用)
 *   参数:   PSC=9599, ARR=65535
 */

#ifndef __TIM_H__
#define __TIM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* ── HAL 定时器句柄 (tim.c 中定义) ── */
extern TIM_HandleTypeDef htim2;  /* 1ms 系统时基, 带中断             */
extern TIM_HandleTypeDef htim3;  /* 备用, 当前仅初始化未启动         */

/* ── 初始化函数 (CubeMX 生成) ── */
void MX_TIM2_Init(void);  /* 配置 TIM2: PSC=9599, ARR=9, 使能 NVIC */
void MX_TIM3_Init(void);  /* 配置 TIM3: PSC=9599, ARR=65535        */

#ifdef __cplusplus
}
#endif

#endif /* __TIM_H__ */
