#include "rtc.h"
#include "io.h"
#include "string.h"
#include "serial.h"

#define CMOS_ADDRESS 0x70
#define CMOS_DATA    0x71

static int get_update_in_progress_flag(void) {
    outb(CMOS_ADDRESS, 0x0A);
    io_wait();
    return (inb(CMOS_DATA) & 0x80);
}

static uint8_t get_rtc_register(int reg) {
    outb(CMOS_ADDRESS, (uint8_t)reg);
    io_wait();
    return inb(CMOS_DATA);
}

void rtc_init(void) {
    serial_printf("[RTC] CMOS Real-Time Clock initialized.\n");
}

void rtc_get_time(rtc_time_t *time) {
    if (!time) return;

    int timeout = 10000;
    while (get_update_in_progress_flag() && timeout > 0) {
        timeout--;
    }

    uint8_t second = get_rtc_register(0x00);
    uint8_t minute = get_rtc_register(0x02);
    uint8_t hour   = get_rtc_register(0x04);
    uint8_t day    = get_rtc_register(0x07);
    uint8_t month  = get_rtc_register(0x08);
    uint8_t year   = get_rtc_register(0x09);

    uint8_t registerB = get_rtc_register(0x0B);

    // Convert BCD to binary values if necessary
    if (!(registerB & 0x04)) {
        second = ((second & 0xF0) >> 1) + ((second & 0xF0) >> 3) + (second & 0x0F);
        minute = ((minute & 0xF0) >> 1) + ((minute & 0xF0) >> 3) + (minute & 0x0F);
        hour   = (((hour & 0xF0) >> 1) + ((hour & 0xF0) >> 3) + (hour & 0x0F) + ((hour & 0x80) ? 0x80 : 0));
        day    = ((day & 0xF0) >> 1) + ((day & 0xF0) >> 3) + (day & 0x0F);
        month  = ((month & 0xF0) >> 1) + ((month & 0xF0) >> 3) + (month & 0x0F);
        year   = ((year & 0xF0) >> 1) + ((year & 0xF0) >> 3) + (year & 0x0F);
    }

    // Convert 12 hour clock to 24 hour clock if necessary
    if (!(registerB & 0x02) && (hour & 0x80)) {
        hour = ((hour & 0x7F) + 12) % 24;
    }

    time->second = second;
    time->minute = minute;
    time->hour   = hour;
    time->day    = day;
    time->month  = month;
    time->year   = 2000 + year;
}

void rtc_print_formatted(char *buffer, size_t max_len) {
    rtc_time_t t;
    rtc_get_time(&t);
    snprintf(buffer, max_len, "%04d-%02d-%02d %02d:%02d:%02d UTC",
             t.year, t.month, t.day, t.hour, t.minute, t.second);
}
