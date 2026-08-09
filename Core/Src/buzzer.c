/**
 * buzzer.c - 蜂鸣器驱动 (暂时禁用)
 */
#include "buzzer.h"

void buzzer_init(void) {}
void buzzer_beep(uint16_t duration_ms) { (void)duration_ms; }
void buzzer_update(void) {}
void buzzer_start_continuous(void) {}
void buzzer_stop(void) {}
uint8_t buzzer_is_ringing(void) { return 0; }
