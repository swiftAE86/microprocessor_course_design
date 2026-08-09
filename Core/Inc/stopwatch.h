/**
 * stopwatch.h - 多跑道运动秒表接口
 *
 * 精度: 10ms (百分秒), 每 10 次 TIM2 中断递增 1
 * 最大计时: 99 分 59.99 秒 (599,999 ticks)
 * 最多记录: 9 条分段时间 (自然排名, 无需排序)
 *
 * 依赖: sys.h (u8/u16/u32 类型别名)
 */

#ifndef __STOPWATCH_H__
#define __STOPWATCH_H__

#include "sys.h"

/* ── 秒表三态 ── */
#define SW_IDLE    0   /* 空闲: 已复位, 显示 0 00.00.00           */
#define SW_RUNNING 1   /* 计时: 走表中, 可掐表存快照              */
#define SW_BROWSE  2   /* 浏览: 停止计时, 循环查看各条记录和排名   */

#define SW_MAX_REC 9   /* 最多存储 9 条分段时间 (限 9 位同学)      */

/* ── 全局变量 ── */
extern uint32_t sw_ticks;                /* 百分秒累计 (每 10ms +1)        */
extern uint8_t  sw_state;                /* 当前状态 IDLE/RUNNING/BROWSE   */
extern uint32_t sw_records[SW_MAX_REC];  /* 记录快照数组 (按先后顺序)       */
extern uint8_t  sw_rec_count;            /* 已存记录数 (0~9)                */
extern uint8_t  sw_browse_idx;           /* 浏览模式下当前查看的记录索引    */

/* ── 函数声明 ── */
void sw_init(void);             /* 秒表归零, 初始化为 SW_IDLE                     */
void sw_update(void);           /* TIM2 ISR 每 10ms 调用: RUNNING 态自增ticks     */
void sw_start(void);            /* 从 SW_IDLE 进入 SW_RUNNING, 开始计时            */
void sw_lap(void);              /* 掐表: 将当前 ticks 快照存入 sw_records[n]       */
                                /*   计时不停止, 记录数+1, 满 9 后忽略             */
void sw_stop_and_browse(void);  /* 停止计时, 进入浏览模式 (无记录则回 IDLE)        */
void sw_browse_next(void);      /* 浏览下一条记录, 取模循环回到第一条               */
void sw_reset(void);            /* 全部复位: ticks=0, count=0, state=IDLE           */
void sw_get_time(uint32_t ticks,                    /* ticks → 分/秒/百分秒 转换    */
                 uint8_t *min, uint8_t *sec, uint8_t *cs);

#endif
