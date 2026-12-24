#include <am.h>

void __am_timer_init() {
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
    volatile uint32_t *timer_low  = (volatile uint32_t *)0x20000000u;
    volatile uint32_t *timer_high = (volatile uint32_t *)0x20000004u;

    uint32_t high1, high2, low;

    do {
        high1 = *timer_high;
        low = *timer_low;
        high2 = *timer_high;
    } while (high1 != high2);

    uptime->us = ((uint64_t)high2 << 32) | low;
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  rtc->second = 0;
  rtc->minute = 0;
  rtc->hour   = 0;
  rtc->day    = 0;
  rtc->month  = 0;
  rtc->year   = 1900;
}
