/**
 * clock.c - 时间/日期/闹钟管理
 * 处理时间递增、日历计算、闹钟比较
 */
#include "clock.h"

/* 全局变量 */
datetime_t g_time;
alarm_t    g_alarm;

/* 每月天数 (非闰年) */
static const u8 days_in_month[] = {
    0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

/**
 * 初始化时钟: 2026-06-24 10:00:00
 */
void clock_init(void)
{
    g_time.year  = 2026;
    g_time.month = 6;
    g_time.day   = 24;
    g_time.hour  = 10;
    g_time.min   = 0;
    g_time.sec   = 0;
    clock_calc_week();

    /* 闹钟默认: 07:00, 关闭 */
    g_alarm.hour    = 7;
    g_alarm.min     = 0;
    g_alarm.enable  = 0;
    g_alarm.ringing = 0;
}

/**
 * 判断闰年
 */
u8 clock_is_leap_year(u16 year)
{
    return ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) ? 1 : 0;
}

/**
 * 获取某月天数
 */
u8 clock_get_days_in_month(u8 month, u16 year)
{
    if (month == 2 && clock_is_leap_year(year))
        return 29;
    if (month >= 1 && month <= 12)
        return days_in_month[month];
    return 30;
}

/**
 * 计算星期 (基姆拉尔森公式, 支持年份 0000-9999)
 */
void clock_calc_week(void)
{
    int32_t y = (int32_t)g_time.year;
    int32_t m = (int32_t)g_time.month;
    int32_t d = (int32_t)g_time.day;
    int32_t w;

    if (m < 3) {
        m += 12;
        y -= 1;  /* 1月/2月视为上一年的13月/14月, year=0时y=-1 */
    }
    /* 基姆拉尔森公式 */
    w = (d + 2*m + 3*(m+1)/5 + y + y/4 - y/100 + y/400 + 1) % 7;
    if (w < 0) w += 7;
    g_time.week = (u8)w; /* 0=Sunday, 1=Monday, ..., 6=Saturday */
}

/**
 * 每秒调用, 时间递增
 */
void clock_tick(void)
{
    g_time.sec++;
    if (g_time.sec >= 60) {
        g_time.sec = 0;
        g_time.min++;
        if (g_time.min >= 60) {
            g_time.min = 0;
            g_time.hour++;
            if (g_time.hour >= 24) {
                g_time.hour = 0;
                g_time.day++;
                clock_calc_week();
                if (g_time.day > clock_get_days_in_month(g_time.month, g_time.year)) {
                    g_time.day = 1;
                    g_time.month++;
                    if (g_time.month > 12) {
                        g_time.month = 1;
                        g_time.year++;
                    }
                }
            }
        }
    }
}

/**
 * 设置时间
 */
void clock_set_time(u8 h, u8 m, u8 s)
{
    g_time.hour = h;
    g_time.min  = m;
    g_time.sec  = s;
}

/**
 * 设置日期 (年: 0000-9999, 月: 1-12, 日: 自动修正到当月最大)
 */
void clock_set_date(u16 y, u8 m, u8 d)
{
    if (y <= 9999)     g_time.year = y;
    if (m >= 1 && m <= 12) g_time.month = m;
    if (d >= 1 && d <= 31) g_time.day = d;
    /* 确保日期合法 (处理大小月、闰年2月) */
    if (g_time.day > clock_get_days_in_month(g_time.month, g_time.year))
        g_time.day = clock_get_days_in_month(g_time.month, g_time.year);
    clock_calc_week();
}

/**
 * 检查闹钟是否触发
 * 返回: 1=触发, 0=未触发
 */
u8 alarm_check(void)
{
    if (g_alarm.enable && !g_alarm.ringing) {
        if (g_time.hour == g_alarm.hour &&
            g_time.min  == g_alarm.min &&
            g_time.sec  == 0) {
            g_alarm.ringing = 1;
            return 1;
        }
    }
    return 0;
}

/**
 * 停止闹钟
 */
void alarm_stop(void)
{
    g_alarm.ringing = 0;
}
