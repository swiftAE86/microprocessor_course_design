/**
 * main.c - 多功能电子时钟
 *
 * KEY0 循环: 日期 → 时间 → 秒表 → 闹钟 → 日期...
 *
 * [时间/日期]  KEY1:校准  KEY2/3:无
 * [校准模式]   KEY1:下一字段  KEY2:+1  KEY3:-1
 * [秒表模式]   KEY1:开始/掐表  KEY2:停止+浏览  KEY3:复位
 * [闹钟模式]   KEY1:设置  KEY2/3:无
 * [闹钟设置]   KEY1:下一字段  KEY2:+1  KEY3:-1
 * [闹钟响铃]   播放大东北, 时钟继续走, 任意键停止
 */
#include "main.h"
#include "tim.h"
#include "gpio.h"
#include "smg.h"
#include "clock.h"
#include "key.h"
#include "stopwatch.h"
#include "buzzer.h"

/* ======================== 模式 ======================== */
#define MODE_DATE       0
#define MODE_TIME       1
#define MODE_STOPWATCH  2
#define MODE_ALARM      3
#define MODE_SET        4
#define MODE_ALARM_SET  5
#define MODE_KEY0_COUNT 4

#define FLD_YEAR  0
#define FLD_MONTH 1
#define FLD_DAY   2
#define FLD_HOUR  3
#define FLD_MIN   4
#define FLD_SEC   5
#define FLD_MAX   6

#define AFLD_ENABLE 0
#define AFLD_HOUR   1
#define AFLD_MIN    2
#define AFLD_MAX    3

#define BLINK_MS  300

/* ======================== 大东北 音符 ======================== */
/* 频率(Hz): C4=262 D4=294 E4=330 F4=349 G4=392 */
static const uint16_t mel_notes[] = {
    294, 294, 262, 294, 440, 262, 440, 262,
    440, 330, 294, 294, 698, 294, 784, 698,
    698, 294, 294, 262, 392, 262, 440
    
};
static const uint16_t mel_durs[] = {
    300, 225, 75, 150,150, 300, 225, 75,
    150, 150, 600, 300, 225, 75, 150, 150,
    150, 150, 225, 75,  150, 150, 600
    
};
#define MEL_LEN (sizeof(mel_notes)/sizeof(mel_notes[0]))

/* ======================== 全局 ======================== */
volatile uint32_t g_sys_tick = 1;

/* ======================== 静态 ======================== */
static uint8_t  mode  = MODE_TIME;
static uint8_t  field = FLD_YEAR;
static uint8_t  blink = 1;
static uint32_t blink_tmr = 0;
static uint8_t  last_sec = 0xFF;

/* 临时值 */
static uint16_t s_year;
static uint8_t  s_month, s_day, s_hour, s_min, s_sec;
static uint8_t  a_enable, a_hour, a_min;

/* ======================== 声明 ======================== */
void SystemClock_Config(void);
static void update_display(void);
static void show_date(void), show_time(void), show_stopwatch(void);
static void show_alarm(void), show_set(void), show_alarm_set(void);
static void enter_set(void), enter_alarm_set(void);
static uint8_t play_note(uint16_t freq, uint16_t dur_ms);
static void play_melody(void);
static void delay_us(uint32_t us);

/* ======================== TIM2 回调 ======================== */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2) {
        g_sys_tick++;
        smg_scan();
        if ((g_sys_tick % 10) == 0) {
            key_scan();
            if (sw_state == SW_RUNNING) sw_update();
            blink_tmr += 10;
            if (blink_tmr >= BLINK_MS) { blink_tmr = 0; blink = !blink; }
        }
        /* 每秒时间递增 (不受闹钟影响) */
        if ((g_sys_tick % 1000) == 0) {
            if (mode != MODE_SET && mode != MODE_ALARM_SET) clock_tick();
        }
    }
}

/* ======================== 系统时钟 ======================== */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 8; RCC_OscInitStruct.PLL.PLLN = 192; /* HSE=8MHz */
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2; RCC_OscInitStruct.PLL.PLLQ = 4;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) Error_Handler();
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK) Error_Handler();
}

/* ======================== 微秒延时 (96MHz校准) ======================== */
static void delay_us(uint32_t us)
{
    uint32_t count = us * 24;  /* 96MHz: ~24次循环/µs */
    while (count--) { __NOP(); }
}

/* ======================== 按键音 (短促嘀声, ~40ms) ======================== */
static void key_beep(void)
{
    uint16_t freq = 1000;                   /* 1kHz */
    uint32_t half = 500000 / freq;          /* 半周期 500µs */
    uint32_t n    = (uint32_t)freq * 40 / 500; /* 40ms 翻转次数 */
    uint32_t i;
    for (i = 0; i < n; i++) {
        BUZZER_ON();  delay_us(half);
        BUZZER_OFF(); delay_us(half);
    }
}

/* ======================== 播放单个音符 (非阻塞检查按键) ======================== */
static uint8_t play_note(uint16_t freq, uint16_t dur_ms)
{
    uint32_t half_us, toggles, i, check_int;

    if (freq == 0) {
        /* 休止符: 等待dur_ms, 每50ms刷新显示+检查按键 */
        uint32_t start = g_sys_tick;
        while ((g_sys_tick - start) < dur_ms) {
            update_display();
            if (key_read() != KEY_NONE) return 0;
        }
        return 1;
    }

    half_us   = 500000 / freq;               /* 半周期(µs) */
    toggles   = (uint32_t)freq * dur_ms / 500; /* 翻转次数 */
    check_int = freq / 10;                    /* 约每100ms检查一次 */
    if (check_int == 0) check_int = 1;

    for (i = 0; i < toggles; i++) {
        BUZZER_ON();  LED_ON();   delay_us(half_us);
        BUZZER_OFF(); LED_OFF();  delay_us(half_us);

        if ((i % check_int) == 0) {
            update_display();                       /* 刷新时间 */
            if (key_read() != KEY_NONE) return 0;   /* 任意键中断 */
        }
    }
    return 1;
}

/* ======================== 播放大东北 (任意键停止) ======================== */
static void play_melody(void)
{
    uint8_t i;
    for (i = 0; i < MEL_LEN; i++) {
        if (!play_note(mel_notes[i], mel_durs[i])) return;
        /* 音符间短暂停顿 */
        delay_us(1000);
        update_display();
        if (key_read() != KEY_NONE) return;
    }
}

/* ======================== 主函数 ======================== */
int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_TIM2_Init();
    MX_TIM3_Init();

    smg_init();
    clock_init();
    sw_init();
    LED_OFF();
    BUZZER_OFF();
    last_sec = g_time.sec;

    __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
    HAL_TIM_Base_Start_IT(&htim2);

    while (1) {
        /* ---- 闹钟响铃 (播放音乐, 时钟继续走) ---- */
        if (g_alarm.ringing) {
            /* 播放前先刷新显示, 确保时间可见 */
            update_display();
            play_melody();
            LED_OFF(); BUZZER_OFF();
            g_alarm.ringing = 0;
            continue;
        }

        /* ---- 闹钟触发检测 ---- */
        if (g_alarm.enable && !g_alarm.ringing) {
            if (g_time.hour == g_alarm.hour &&
                g_time.min  == g_alarm.min &&
                g_time.sec  == 0 &&
                last_sec != 0) {
                g_alarm.ringing = 1;
                continue;
            }
        }
        last_sec = g_time.sec;

        uint8_t key = key_read();

        /* 按键音: 任何有效按键都响一声 */
        if (key != KEY_NONE) key_beep();

        /* ---- KEY0: 循环切换模式 ---- */
        if (key == KEY0_SHORT && mode < MODE_KEY0_COUNT) {
            mode = (mode + 1) % MODE_KEY0_COUNT;
            if (mode == MODE_STOPWATCH) sw_reset();
        }

        /* ---- 各模式 ---- */
        switch (mode) {
        case MODE_DATE:
            if (key == KEY1_SHORT) enter_set(); break;
        case MODE_TIME:
            if (key == KEY1_SHORT) enter_set(); break;

        case MODE_STOPWATCH:
            switch (sw_state) {
            case SW_IDLE:
                if (key==KEY1_SHORT) sw_start();
                else if (key==KEY3_SHORT) sw_reset(); break;
            case SW_RUNNING:
                if (key==KEY1_SHORT) sw_lap();
                else if (key==KEY2_SHORT) sw_stop_and_browse();
                else if (key==KEY3_SHORT) sw_reset(); break;
            case SW_BROWSE:
                if (key==KEY2_SHORT) sw_browse_next();
                else if (key==KEY3_SHORT) sw_reset(); break;
            }
            break;

        case MODE_ALARM:
            if (key == KEY1_SHORT) enter_alarm_set(); break;

        case MODE_SET:
            if (key == KEY1_SHORT) {
                if (++field >= FLD_MAX) {
                    clock_set_date(s_year,s_month,s_day);
                    clock_set_time(s_hour,s_min,s_sec);
                    mode = MODE_TIME;
                }
            } else if (key == KEY2_SHORT) {
                switch (field) {
                    case FLD_YEAR:  s_year=(s_year>=9999)?0:s_year+1; break;
                    case FLD_MONTH: s_month=(s_month>=12)?1:s_month+1; break;
                    case FLD_DAY: { uint8_t d=clock_get_days_in_month(s_month,s_year);
                                    s_day=(s_day>=d)?1:s_day+1; } break;
                    case FLD_HOUR: s_hour=(s_hour+1)%24; break;
                    case FLD_MIN:  s_min=(s_min+1)%60;  break;
                    case FLD_SEC:  s_sec=(s_sec+1)%60;  break;
                }
            } else if (key == KEY3_SHORT) {
                switch (field) {
                    case FLD_YEAR:  s_year=(s_year==0)?9999:s_year-1; break;
                    case FLD_MONTH: s_month=(s_month<=1)?12:s_month-1; break;
                    case FLD_DAY: { uint8_t d=clock_get_days_in_month(s_month,s_year);
                                    s_day=(s_day<=1)?d:s_day-1; } break;
                    case FLD_HOUR: s_hour=(s_hour==0)?23:s_hour-1; break;
                    case FLD_MIN:  s_min=(s_min==0)?59:s_min-1;  break;
                    case FLD_SEC:  s_sec=(s_sec==0)?59:s_sec-1;  break;
                }
            }
            break;

        case MODE_ALARM_SET:
            if (key == KEY1_SHORT) {
                if (++field >= AFLD_MAX) {
                    g_alarm.enable=a_enable; g_alarm.hour=a_hour; g_alarm.min=a_min;
                    mode = MODE_ALARM;
                }
            } else if (key == KEY2_SHORT) {
                switch (field) {
                    case AFLD_ENABLE: a_enable=!a_enable; break;
                    case AFLD_HOUR:   a_hour=(a_hour+1)%24;   break;
                    case AFLD_MIN:    a_min=(a_min+1)%60;     break;
                }
            } else if (key == KEY3_SHORT) {
                switch (field) {
                    case AFLD_ENABLE: a_enable=!a_enable; break;
                    case AFLD_HOUR:   a_hour=(a_hour==0)?23:a_hour-1; break;
                    case AFLD_MIN:    a_min=(a_min==0)?59:a_min-1;   break;
                }
            }
            break;
        }

        update_display();
    }
}

/* ======================== 显示 ======================== */
static void update_display(void)
{
    switch (mode) {
        case MODE_DATE:      show_date();      break;
        case MODE_TIME:      show_time();      break;
        case MODE_STOPWATCH: show_stopwatch(); break;
        case MODE_ALARM:     show_alarm();     break;
        case MODE_SET:       show_set();       break;
        case MODE_ALARM_SET: show_alarm_set(); break;
    }
}

static void show_date(void) {
    smg_set_digit(0,(g_time.year/1000)%10,0); smg_set_digit(1,(g_time.year/100)%10,0);
    smg_set_digit(2,(g_time.year/10)%10,0);   smg_set_digit(3,g_time.year%10,1);
    smg_set_digit(4,g_time.month/10,0);       smg_set_digit(5,g_time.month%10,1);
    smg_set_digit(6,g_time.day/10,0);         smg_set_digit(7,g_time.day%10,0);
}

static void show_time(void) {
    smg_set_digit(0,g_time.hour/10,0); smg_set_digit(1,g_time.hour%10,1);
    smg_set_digit(2,g_time.min/10,0);  smg_set_digit(3,g_time.min%10,1);
    smg_set_digit(4,g_time.sec/10,0);  smg_set_digit(5,g_time.sec%10,0);
    smg_set_digit(6,SEG_BLANK,0);      smg_set_digit(7,SEG_BLANK,0);
}

static void show_stopwatch(void) {
    uint8_t min,sec,cs,dn; uint32_t t;
    if(sw_state==SW_BROWSE){ dn=sw_browse_idx+1; t=sw_records[sw_browse_idx]; }
    else { dn=sw_rec_count; t=sw_ticks; }
    sw_get_time(t,&min,&sec,&cs);
    smg_set_digit(0,dn%10,0); smg_set_digit(1,SEG_BLANK,0);
    smg_set_digit(2,min/10,0); smg_set_digit(3,min%10,1);
    smg_set_digit(4,sec/10,0); smg_set_digit(5,sec%10,1);
    smg_set_digit(6,cs/10,0);  smg_set_digit(7,cs%10,0);
}

static void show_alarm(void) {
    smg_set_digit(0,g_alarm.enable?SEG_1:SEG_0,0);
    smg_set_digit(1,SEG_BLANK,0); smg_set_digit(2,SEG_BLANK,0);
    smg_set_digit(3,SEG_BLANK,0);
    smg_set_digit(4,g_alarm.hour/10,0); smg_set_digit(5,g_alarm.hour%10,1);
    smg_set_digit(6,g_alarm.min/10,0);  smg_set_digit(7,g_alarm.min%10,0);
}

static void show_set(void) {
    uint8_t b=blink;
    if(field<=FLD_DAY){
        if(field==FLD_YEAR&&!b){smg_set_digit(0,SEG_BLANK,0);smg_set_digit(1,SEG_BLANK,0);
          smg_set_digit(2,SEG_BLANK,0);smg_set_digit(3,SEG_BLANK,0);}
        else{smg_set_digit(0,(s_year/1000)%10,0);smg_set_digit(1,(s_year/100)%10,0);
          smg_set_digit(2,(s_year/10)%10,0);smg_set_digit(3,s_year%10,1);}
        if(field==FLD_MONTH&&!b){smg_set_digit(4,SEG_BLANK,0);smg_set_digit(5,SEG_BLANK,0);}
        else{smg_set_digit(4,s_month/10,0);smg_set_digit(5,s_month%10,1);}
        if(field==FLD_DAY&&!b){smg_set_digit(6,SEG_BLANK,0);smg_set_digit(7,SEG_BLANK,0);}
        else{smg_set_digit(6,s_day/10,0);smg_set_digit(7,s_day%10,0);}
    }else{
        if(field==FLD_HOUR&&!b){smg_set_digit(0,SEG_BLANK,0);smg_set_digit(1,SEG_BLANK,0);}
        else{smg_set_digit(0,s_hour/10,0);smg_set_digit(1,s_hour%10,1);}
        if(field==FLD_MIN&&!b){smg_set_digit(2,SEG_BLANK,0);smg_set_digit(3,SEG_BLANK,0);}
        else{smg_set_digit(2,s_min/10,0);smg_set_digit(3,s_min%10,1);}
        if(field==FLD_SEC&&!b){smg_set_digit(4,SEG_BLANK,0);smg_set_digit(5,SEG_BLANK,0);}
        else{smg_set_digit(4,s_sec/10,0);smg_set_digit(5,s_sec%10,0);}
        smg_set_digit(6,SEG_BLANK,0); smg_set_digit(7,SEG_BLANK,0);
    }
}

static void show_alarm_set(void) {
    uint8_t b=blink;
    if(field==AFLD_ENABLE&&!b) smg_set_digit(0,SEG_BLANK,0);
    else smg_set_digit(0,a_enable?SEG_1:SEG_0,0);
    smg_set_digit(1,SEG_BLANK,0); smg_set_digit(2,SEG_BLANK,0); smg_set_digit(3,SEG_BLANK,0);
    if(field==AFLD_HOUR&&!b){smg_set_digit(4,SEG_BLANK,0);smg_set_digit(5,SEG_BLANK,0);}
    else{smg_set_digit(4,a_hour/10,0);smg_set_digit(5,a_hour%10,1);}
    if(field==AFLD_MIN&&!b){smg_set_digit(6,SEG_BLANK,0);smg_set_digit(7,SEG_BLANK,0);}
    else{smg_set_digit(6,a_min/10,0);smg_set_digit(7,a_min%10,0);}
}

/* ======================== 进入设置 ======================== */
static void enter_set(void) {
    mode=MODE_SET; field=FLD_YEAR; blink=1; blink_tmr=0;
    s_year=g_time.year; s_month=g_time.month; s_day=g_time.day;
    s_hour=g_time.hour; s_min=g_time.min; s_sec=g_time.sec;
}
static void enter_alarm_set(void) {
    mode=MODE_ALARM_SET; field=AFLD_ENABLE; blink=1; blink_tmr=0;
    a_enable=g_alarm.enable; a_hour=g_alarm.hour; a_min=g_alarm.min;
}

/* ======================== 错误处理 ======================== */
void Error_Handler(void) { __disable_irq(); while(1){} }
