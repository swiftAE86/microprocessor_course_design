/**
 * clock.h - 时钟/日历/闹钟 数据结构与接口
 *
 * 依赖: sys.h (提供 u8/u16/u32 类型别名)
 */

#ifndef __CLOCK_H__
#define __CLOCK_H__

#include "sys.h"

/* ─────────────────────────────────────────────────────────────
 * datetime_t — 完整日期时间结构体
 * 存储北京时间: 年(0~9999) 月(1~12) 日(1~31)
 *              时(0~23) 分/秒(0~59) 星期(0=日~6=六)
 * ───────────────────────────────────────────────────────────── */
typedef struct {
    uint8_t  sec;      /* 秒  0~59                    */
    uint8_t  min;      /* 分  0~59                    */
    uint8_t  hour;     /* 时  0~23                    */
    uint8_t  day;      /* 日  1~31                    */
    uint8_t  month;    /* 月  1~12                    */
    uint16_t year;     /* 年  0000~9999               */
    uint8_t  week;     /* 星期 0=周日 1=周一 ... 6=周六 */
} datetime_t;

/* ─────────────────────────────────────────────────────────────
 * alarm_t — 闹钟配置结构体
 * 独立于 datetime_t, 可单独开关和时间设置
 * ───────────────────────────────────────────────────────────── */
typedef struct {
    uint8_t hour;      /* 闹钟设定时  0~23    */
    uint8_t min;       /* 闹钟设定分  0~59    */
    uint8_t enable;    /* 闹钟开关    0=关 1=开 */
    uint8_t ringing;   /* 响铃状态    0=未响 1=响铃中 */
} alarm_t;

/* ── 全局变量 (clock.c 中定义) ── */
extern datetime_t g_time;    /* 当前系统时间         */
extern alarm_t    g_alarm;   /* 闹钟配置与状态       */

/* ── 初始化 ── */
void clock_init(void);       /* 设置初始时间 2026-06-24 10:00:00, 闹钟默认关 */

/* ── 时间走时 ── */
void clock_tick(void);       /* 每秒调用: 秒→分→时→日→月→年 级联进位 */

/* ── 设置时间/日期 ── */
void clock_set_time(uint8_t h, uint8_t m, uint8_t s);           /* 直接设时/分/秒 */
void clock_set_date(uint16_t y, uint8_t m, uint8_t d);          /* 设年/月/日, 自动修正非法日期 */

/* ── 日历计算 ── */
uint8_t clock_get_days_in_month(uint8_t month, uint16_t year);  /* 返回指定年月最大天数 */
uint8_t clock_is_leap_year(uint16_t year);                      /* 闰年判断: 1=闰 0=平 */
void    clock_calc_week(void);                                  /* 根据年月日计算星期 */

/* ── 闹钟 ── */
uint8_t alarm_check(void);     /* 检测闹钟是否触发, 返回 1=触发 */
void    alarm_stop(void);      /* 停止响铃, 清除 ringing 标志   */

#endif
