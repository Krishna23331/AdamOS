/* Goldfish RTC (QEMU virt): nanoseconds since 1970, shown as UTC. */
#include "rtc.h"
#include "string.h"
#include "platform.h"
#include "interrupts.h"

void rtc_init(void) {}

void rtc_get_time(rtc_time_t *t) {
    if (!t) return;
#ifdef VAJRA
    uint32_t secs = timer_get_uptime_sec();  /* no RTC: time since boot */
#else
    uint32_t lo = MMIO32(RTC_BASE);        /* reading LOW latches HIGH */
    uint32_t hi = MMIO32(RTC_BASE + 4);
    uint64_t ns = ((uint64_t)hi << 32) | lo;
    uint32_t secs = (uint32_t)(ns / 1000000000ull);
#endif

    t->second = secs % 60;
    t->minute = (secs / 60) % 60;
    t->hour   = (secs / 3600) % 24;

    /* days since epoch to year/month/day */
    uint32_t z = secs / 86400 + 719468;
    uint32_t era = z / 146097;
    uint32_t doe = z - era * 146097;
    uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    uint32_t mp = (5 * doy + 2) / 153;
    t->day   = doy - (153 * mp + 2) / 5 + 1;
    t->month = mp < 10 ? mp + 3 : mp - 9;
    t->year  = yoe + era * 400 + (t->month <= 2);
}

void rtc_print_formatted(char *buffer, size_t max_len) {
    rtc_time_t t;
    rtc_get_time(&t);
    snprintf(buffer, max_len, "%04d-%02d-%02d %02d:%02d:%02d UTC",
             t.year, t.month, t.day, t.hour, t.minute, t.second);
}
