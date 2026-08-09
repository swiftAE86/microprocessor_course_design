/**
 * key.c - 按键扫描与消抖
 * 按键: PA0=KEY0, PC8=KEY1, PC9=KEY2, PD2=KEY3 (按下低电平)
 */
#include "key.h"

/* 每个按键的消抖计数和状态 */
static u8 key_debounce[4] = {0};  /* 连续检测到按下(低电平)的次数 */
static u8 key_released[4] = {1, 1, 1, 1};  /* 按键已释放标志, 初始化为已释放 */
static u16 key_hold_time[4] = {0};/* 按下持续时间(ms) */
static u8 key_event = KEY_NONE;   /* 当前按键事件 */

/**
 * 读取指定按键的当前电平 (0=按下, 1=释放)
 * 注意: KEY0(PA0)使用下拉电阻, 按下=高电平, 与KEY1-3极性相反!
 */
u8 key_get_state(u8 k)
{
    switch (k) {
        case 0: return PAin(0) ? 0 : 1;  /* PA0: PULLDOWN, HIGH=按下 → 返回0 */
        case 1: return KEY1_PIN ? 1 : 0; /* PC8: PULLUP,   LOW=按下  → 返回0 */
        case 2: return KEY2_PIN ? 1 : 0; /* PC9: PULLUP,   LOW=按下  → 返回0 */
        case 3: return KEY3_PIN ? 1 : 0; /* PD2: PULLUP,   LOW=按下  → 返回0 */
        default: return 1;
    }
}

/**
 * 按键扫描 (每10ms由TIM2 ISR调用)
 */
void key_scan(void)
{
    u8 i;
    u8 raw[4];

    /* 读取原始电平 */
    raw[0] = key_get_state(0);
    raw[1] = key_get_state(1);
    raw[2] = key_get_state(2);
    raw[3] = key_get_state(3);

    for (i = 0; i < 4; i++) {
        if (raw[i] == 0) {  /* 检测到低电平(按下) */
            if (key_debounce[i] < KEY_DEBOUNCE_MS) {
                key_debounce[i]++;
            }
            if (key_debounce[i] >= KEY_DEBOUNCE_MS && key_released[i]) {
                /* 确认按下 */
                key_released[i] = 0;
                key_hold_time[i] = 0;
                /* 生成按键事件 */
                if (i == 0)      key_event = KEY0_SHORT;
                else if (i == 1) key_event = KEY1_SHORT;
                else if (i == 2) key_event = KEY2_SHORT;
                else if (i == 3) key_event = KEY3_SHORT;
            }
            if (key_debounce[i] >= KEY_DEBOUNCE_MS) {
                key_hold_time[i] += 10;  /* 每次扫描+10ms */
                /* 长按检测 (仅KEY0) */
                if (i == 0 && key_hold_time[i] >= KEY_LONG_PRESS_MS && !key_released[i]) {
                    key_event = KEY0_LONG;
                    key_released[i] = 0;  /* 防止重复触发 */
                }
            }
        } else {  /* 高电平(释放) */
            key_debounce[i] = 0;
            key_released[i] = 1;
            key_hold_time[i] = 0;
        }
    }
}

/**
 * 读取并清除按键事件
 * 返回: KEY_NONE / KEY0_SHORT / KEY0_LONG / KEY1_SHORT / KEY2_SHORT / KEY3_SHORT
 */
u8 key_read(void)
{
    u8 evt = key_event;
    key_event = KEY_NONE;
    return evt;
}
