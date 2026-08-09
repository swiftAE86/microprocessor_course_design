/**
 * smg.c - 8位数码管显示驱动
 *
 * 硬件: 74HC595 (段选) + 74HC138 (位选)
 * 595: PB3=DAT, PB4=LCLK, PB5=SCK
 * 138: PC10=A0, PC11=A1, PC12=A2
 *
 * 74HC595 移位方向: LSB first
 * 移位后 QA=bit7, QB=bit6, QC=bit5, QD=bit4,
 *           QE=bit3, QF=bit2, QG=bit1, QH=bit0
 * 硬件连接: QA→A, QB→B, QC→C, QD→D, QE→E, QF→F, QG→G, QH→DP
 * 所以段码字节: bit7=A, bit6=B, bit5=C, bit4=D, bit3=E, bit2=F, bit1=G, bit0=DP
 */
#include "smg.h"

/* 段码表 (共阴极, 位定义: A B C D E F G DP, DP=bit0) */
static const u8 seg_code_table[] = {
    0xFC, /* 0: 0b11111100 */
    0x60, /* 1: 0b01100000 */
    0xDA, /* 2: 0b11011010 */
    0xF2, /* 3: 0b11110010 */
    0x66, /* 4: 0b01100110 */
    0xB6, /* 5: 0b10110110 */
    0xBE, /* 6: 0b10111110 */
    0xE0, /* 7: 0b11100000 */
    0xFE, /* 8: 0b11111110 */
    0xF6, /* 9: 0b11110110 */
    0xEE, /* A: 0b11101110 */
    0x3E, /* b: 0b00111110 */
    0x9C, /* C: 0b10011100 */
    0x7A, /* d: 0b01111010 */
    0x9E, /* E: 0b10011110 */
    0x8E, /* F: 0b10001110 */
    0x02, /* -: 0b00000010 (仅G段) */
    0x00, /* 空白 */
};

/* 显示缓冲区 */
u8 smg_buf[8] = {0};

/* 当前正在扫描的位 */
static u8 scan_pos = 0;

/**
 * 初始化数码管硬件
 */
void smg_init(void)
{
    u8 i;
    for (i = 0; i < 8; i++) smg_buf[i] = 0x00;

    LED_DS   = 0;
    LED_SCK  = 0;
    LED_LCLK = 0;

    LED_A0 = 0;
    LED_A1 = 0;
    LED_A2 = 0;

    scan_pos = 0;
}

/**
 * 设置某位数码管显示内容
 * pos: 0~7
 * seg_val: 段码索引 (SEG_0 ~ SEG_BLANK)
 * dp: 1=点亮小数点, 0=灭
 */
void smg_set_digit(u8 pos, u8 seg_val, u8 dp)
{
    if (pos > 7) return;
    smg_buf[pos] = seg_code_table[seg_val];
    if (dp) smg_buf[pos] |= SEG_DP;  /* SEG_DP = 0x01 (bit0) */
}

/**
 * 直接设置段码字节
 */
void smg_set_raw(u8 pos, u8 raw_byte)
{
    if (pos > 7) return;
    smg_buf[pos] = raw_byte;
}

/**
 * 清空显示缓冲区
 */
void smg_clear(void)
{
    u8 i;
    for (i = 0; i < 8; i++) smg_buf[i] = 0x00;
}

/**
 * 数码管动态扫描 (TIM2 ISR 调用, 每1ms一次)
 * 每次刷新一位, 8ms完成一轮
 */
void smg_scan(void)
{
    u8 seg_data;
    u8 i;

    seg_data = smg_buf[scan_pos];

    /* 74HC595 移位输出 (LSB first: bit0先出→最后在QH, bit7后出→最后在QA) */
    for (i = 0; i < 8; i++)
    {
        LED_DS = (seg_data >> i) & 0x01;
        LED_SCK = 0;
        __NOP(); __NOP(); __NOP(); __NOP();
        LED_SCK = 1;  /* 上升沿移位 */
        __NOP(); __NOP(); __NOP(); __NOP();
    }

    /* 设置74HC138位选 */
    LED_A0 = scan_pos & 0x01;
    LED_A1 = (scan_pos >> 1) & 0x01;
    LED_A2 = (scan_pos >> 2) & 0x01;

    /* 锁存: RCLK上升沿将移位寄存器数据输出到并行口 */
    LED_LCLK = 0;
    __NOP(); __NOP(); __NOP(); __NOP();
    LED_LCLK = 1;  /* 上升沿锁存 */
    __NOP(); __NOP(); __NOP(); __NOP();
    LED_LCLK = 0;

    scan_pos++;
    if (scan_pos >= 8) scan_pos = 0;
}

/**
 * 获取段码字节
 */
u8 smg_get_seg_code(u8 idx)
{
    if (idx > 17) return 0x00;
    return seg_code_table[idx];
}
