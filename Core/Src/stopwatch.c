/**
 * stopwatch.c - 运动秒表 (多跑道计时)
 *
 * 精度: 10ms (百分秒)
 * 最大计时: 99分59.99秒
 * 最多记录: 9条
 *
 * KEY1: 开始 / 记录(掐表)
 * KEY2: 停止并浏览记录
 * KEY3: 复位
 */
#include "stopwatch.h"

uint32_t sw_ticks      = 0;
uint8_t  sw_state      = SW_IDLE;
uint32_t sw_records[SW_MAX_REC] = {0};
uint8_t  sw_rec_count  = 0;
uint8_t  sw_browse_idx = 0;

void sw_init(void)
{
    sw_ticks      = 0;
    sw_state      = SW_IDLE;
    sw_rec_count  = 0;
    sw_browse_idx = 0;
}

/* 每10ms调用 */
void sw_update(void)
{
    if (sw_state == SW_RUNNING) {
        sw_ticks++;
        /* 最大 99:59.99 = 599999 */
        if (sw_ticks > 599999) sw_ticks = 0;
    }
}

void sw_start(void)
{
    if (sw_state == SW_IDLE) {
        sw_state = SW_RUNNING;
    }
}

/* 掐表: 记录当前时间, 计时不停止 */
void sw_lap(void)
{
    if (sw_state == SW_RUNNING && sw_rec_count < SW_MAX_REC) {
        sw_records[sw_rec_count] = sw_ticks;
        sw_rec_count++;
    }
}

/* 停止计时, 进入浏览模式 (无记录则回到空闲) */
void sw_stop_and_browse(void)
{
    if (sw_rec_count > 0) {
        sw_state = SW_BROWSE;
        sw_browse_idx = 0;
    } else {
        sw_state = SW_IDLE;
    }
}

/* 浏览下一条 */
void sw_browse_next(void)
{
    if (sw_state == SW_BROWSE && sw_rec_count > 0) {
        sw_browse_idx = (sw_browse_idx + 1) % sw_rec_count;
    }
}

/* 全部复位 */
void sw_reset(void)
{
    sw_state      = SW_IDLE;
    sw_ticks      = 0;
    sw_rec_count  = 0;
    sw_browse_idx = 0;
}

/* 将 ticks(百分秒) 转为 分/秒/百分秒 */
void sw_get_time(uint32_t ticks, uint8_t *min, uint8_t *sec, uint8_t *cs)
{
    *min = ticks / 6000;         /* 6000cs = 1分钟 */
    *sec = (ticks % 6000) / 100;
    *cs  = ticks % 100;
}
