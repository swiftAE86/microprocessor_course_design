/**
 * key.h - 四键扫描接口
 *
 * 硬件差异:
 *   KEY0(PA0): 外接下拉, 按下=HIGH → key_get_state() 内部取反
 *   KEY1(PC8), KEY2(PC9), KEY3(PD2): 内部上拉, 按下=LOW
 *   key_scan() 每 10ms 由 TIM2 ISR 调用, 3 次确认消抖 (30ms)
 *
 * 依赖: sys.h (PAin/PCin/PDin 位带宏)
 */

#ifndef __KEY_H__
#define __KEY_H__

#include "sys.h"

/* ── 按键原始电平读取 (位带直读, 单周期) ── */
#define KEY0_PIN  PAin(0)   /* PA0, 下拉: HIGH=按下 */
#define KEY1_PIN  PCin(8)   /* PC8, 上拉: LOW=按下  */
#define KEY2_PIN  PCin(9)   /* PC9, 上拉: LOW=按下  */
#define KEY3_PIN  PDin(2)   /* PD2, 上拉: LOW=按下  */

/* ── 按键事件码 (key_read() 返回) ── */
#define KEY_NONE     0   /* 无按键                     */
#define KEY0_SHORT   1   /* KEY0 短按 (< 1s)            */
#define KEY0_LONG    2   /* KEY0 长按 (>= 1s)           */
#define KEY1_SHORT   3   /* KEY1 短按                    */
#define KEY2_SHORT   4   /* KEY2 短按                    */
#define KEY3_SHORT   5   /* KEY3 短按                    */

/* ── 消抖与长按参数 ── */
#define KEY_DEBOUNCE_MS   3     /* 连续确认次数 (3 次 × 10ms = 30ms) */
#define KEY_LONG_PRESS_MS  1000 /* 长按阈值 (毫秒)                    */

/* ── 函数声明 ── */
void    key_scan(void);              /* 每 10ms 调用: 采样 + 消抖 + 事件生成 */
uint8_t key_read(void);              /* 读取并清除事件 (主循环调用)             */
uint8_t key_get_state(uint8_t k);    /* 读取指定按键归一化电平: 0=按下 1=释放 */

#endif
