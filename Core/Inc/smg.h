/**
 * smg.h - 8位数码管显示驱动接口
 *
 * 硬件: 74HC595 段选 (PB3=DS, PB5=SCK, PB4=LCLK)
 *       74HC138 位选 (PC10=A0, PC11=A1, PC12=A2)
 *
 * 段码字节 (LSB first 移位后):
 *   QA=bit7→A, QB=bit6→B, QC=bit5→C, QD=bit4→D
 *   QE=bit3→E, QF=bit2→F, QG=bit1→G, QH=bit0→DP
 *
 * 依赖: sys.h (PBout/PCout 位带宏)
 */

#ifndef _LED_SMG_H
#define _LED_SMG_H
#include "sys.h"

/* ── 74HC138 位选引脚 (3-8 译码器地址输入) ── */
#define LED_A0 PCout(10)  /* 地址位 0 → Y0~Y7 选通 1 路公共阴极 */
#define LED_A1 PCout(11)  /* 地址位 1 */
#define LED_A2 PCout(12)  /* 地址位 2 */

/* ── 74HC595 控制引脚 ── */
#define LED_DS   PBout(3)  /* 串行数据输入 (SER), 移位前先就位 */
#define LED_LCLK PBout(4)  /* 锁存时钟 (RCLK), 上升沿将移位寄存器的 8 位锁存到并行输出 */
#define LED_SCK  PBout(5)  /* 移位时钟 (SRCLK), 上升沿将 DS 上的 1 bit 移入 */

/* ── 显示缓冲区: 8 位 × 1 字节段码 ── */
extern uint8_t smg_buf[8];

/* ── 段码查表索引 (共 18 个图案) ── */
#define SEG_0     0    /* 数字 0 */
#define SEG_1     1    /* 数字 1 */
#define SEG_2     2    /* 数字 2 */
#define SEG_3     3    /* 数字 3 */
#define SEG_4     4    /* 数字 4 */
#define SEG_5     5    /* 数字 5 */
#define SEG_6     6    /* 数字 6 */
#define SEG_7     7    /* 数字 7 */
#define SEG_8     8    /* 数字 8 */
#define SEG_9     9    /* 数字 9 */
#define SEG_A    10    /* 字母 A */
#define SEG_B    11    /* 字母 b */
#define SEG_C    12    /* 字母 C */
#define SEG_D    13    /* 字母 d */
#define SEG_E    14    /* 字母 E */
#define SEG_F    15    /* 字母 F */
#define SEG_DASH 16    /* 连字符 - */
#define SEG_BLANK 17   /* 全灭 */

#define SEG_DP   0x01 /* 小数点掩码: bit0=DP, 与段码 OR 即可点亮 */

/* ── 函数声明 ── */
void smg_init(void);                                          /* 初始化控制线和缓冲区 */
void smg_set_digit(uint8_t pos, uint8_t seg_val, uint8_t dp); /* 设某位: 位置(0~7)+段码索引+DP */
void smg_set_raw(uint8_t pos, uint8_t raw_byte);              /* 直接写入段码字节 */
void smg_clear(void);                                         /* 清空全部缓冲 (全灭) */
void smg_scan(void);                                          /* TIM2 ISR 调用: 扫描 1 位 */
uint8_t smg_get_seg_code(uint8_t idx);                        /* 取段码索引对应的字节值 */

#endif
