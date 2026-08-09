/**
 * buzzer.h - 蜂鸣器 & LED 底层控制宏
 *
 * BSRR (Bit Set/Reset Register) 原子操作:
 *   低 16 位 (BSx): 写 1 → 对应引脚输出 HIGH (原子置位)
 *   高 16 位 (BRx): 写 1 → 对应引脚输出 LOW  (原子复位)
 *   写 0 的位无影响, 无需读-改-写, 无竞态风险
 *
 * 硬件:
 *   PB8: 蜂鸣器, NPN 三极管驱动, LOW=响 HIGH=关
 *   PC0: LED, 阳极→VCC→220Ω→LED→PC0, LOW=亮 HIGH=灭
 *
 * 依赖: sys.h → stm32f4xx.h (GPIOB/GPIOC 寄存器定义)
 */

#ifndef __BUZZER_H__
#define __BUZZER_H__

#include "sys.h"

/* ── 蜂鸣器: PB8, 低电平有效 ── */
#define BUZZER_ON()   (GPIOB->BSRR = (uint32_t)(1 << 24))  /* BR8: PB8→LOW, 三极管导通, 蜂鸣器响 */
#define BUZZER_OFF()  (GPIOB->BSRR = (uint32_t)(1 << 8))   /* BS8: PB8→HIGH, 三极管截止, 蜂鸣器关 */

/* ── LED 指示: PC0, 低电平亮 (共阳接法) ── */
#define LED_ON()      (GPIOC->BSRR = (uint32_t)(1 << 16))  /* BR0: PC0→LOW, LED 两端正向压降, 点亮 */
#define LED_OFF()     (GPIOC->BSRR = (uint32_t)(1 << 0))   /* BS0: PC0→HIGH, LED 两端等电位, 熄灭 */

#endif
