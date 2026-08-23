#include "string.h"

void *memset(void *dest, int val, size_t len) {
    uint8_t *ptr = (uint8_t *)dest;
    uint8_t v = (uint8_t)val;
    for (size_t i = 0; i < len; i++) {
        ptr[i] = v;
    }
    return dest;
}

void *memcpy(void *dest, const void *src, size_t len) {
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < len; i++) {
        d[i] = s[i];
    }
    return dest;
}

void *memmove(void *dest, const void *src, size_t len) {
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;
    if (d < s) {
        for (size_t i = 0; i < len; i++) {
            d[i] = s[i];
        }
    } else if (d > s) {
        for (size_t i = len; i > 0; i--) {
            d[i - 1] = s[i - 1];
        }
    }
    return dest;
}

int memcmp(const void *s1, const void *s2, size_t n) {
    const uint8_t *p1 = (const uint8_t *)s1;
    const uint8_t *p2 = (const uint8_t *)s2;
    for (size_t i = 0; i < n; i++) {
        if (p1[i] != p2[i]) {
            return (int)p1[i] - (int)p2[i];
        }
    }
    return 0;
}

size_t strlen(const char *str) {
    size_t len = 0;
    if (!str) return 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

int strcmp(const char *s1, const char *s2) {
    if (!s1 || !s2) return (s1 == s2) ? 0 : (s1 ? 1 : -1);
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

int strncmp(const char *s1, const char *s2, size_t n) {
    if (n == 0) return 0;
    if (!s1 || !s2) return (s1 == s2) ? 0 : (s1 ? 1 : -1);
    while (n > 1 && *s1 && (*s1 == *s2)) {
        s1++;
        s2++;
        n--;
    }
    return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

char *strcpy(char *dest, const char *src) {
    char *ret = dest;
    while ((*dest++ = *src++))
        ;
    return ret;
}

char *strncpy(char *dest, const char *src, size_t n) {
    char *ret = dest;
    size_t i = 0;
    for (; i < n && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    for (; i < n; i++) {
        dest[i] = '\0';
    }
    return ret;
}

char *strcat(char *dest, const char *src) {
    char *ret = dest;
    while (*dest) dest++;
    while ((*dest++ = *src++))
        ;
    return ret;
}

char *strncat(char *dest, const char *src, size_t n) {
    char *ret = dest;
    while (*dest) dest++;
    size_t i = 0;
    while (i < n && *src) {
        *dest++ = *src++;
        i++;
    }
    *dest = '\0';
    return ret;
}

char *strchr(const char *s, int c) {
    if (!s) return NULL;
    while (*s != (char)c) {
        if (!*s) return NULL;
        s++;
    }
    return (char *)s;
}

char *strstr(const char *haystack, const char *needle) {
    if (!haystack || !needle) return NULL;
    if (!*needle) return (char *)haystack;
    for (; *haystack != '\0'; haystack++) {
        if (*haystack == *needle) {
            const char *h = haystack;
            const char *n = needle;
            while (*h && *n && *h == *n) {
                h++;
                n++;
            }
            if (!*n) return (char *)haystack;
        }
    }
    return NULL;
}

int isdigit(int c) { return c >= '0' && c <= '9'; }
int isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isspace(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }
int toupper(int c) { return (c >= 'a' && c <= 'z') ? (c - 32) : c; }
int tolower(int c) { return (c >= 'A' && c <= 'Z') ? (c + 32) : c; }

int atoi(const char *str) {
    int res = 0;
    int sign = 1;
    while (isspace(*str)) str++;
    if (*str == '-') {
        sign = -1;
        str++;
    } else if (*str == '+') {
        str++;
    }
    while (isdigit(*str)) {
        res = res * 10 + (*str - '0');
        str++;
    }
    return sign * res;
}

static void reverse(char *str, int length) {
    int start = 0;
    int end = length - 1;
    while (start < end) {
        char temp = str[start];
        str[start] = str[end];
        str[end] = temp;
        start++;
        end--;
    }
}

void itoa(int value, char *str, int base) {
    int i = 0;
    bool is_neg = false;

    if (value == 0) {
        str[i++] = '0';
        str[i] = '\0';
        return;
    }

    if (value < 0 && base == 10) {
        is_neg = true;
        value = -value;
    }

    while (value != 0) {
        int rem = (unsigned int)value % base;
        str[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
        value = (unsigned int)value / base;
    }

    if (is_neg) {
        str[i++] = '-';
    }
    str[i] = '\0';
    reverse(str, i);
}

void uitoa(uint32_t value, char *str, int base) {
    int i = 0;
    if (value == 0) {
        str[i++] = '0';
        str[i] = '\0';
        return;
    }

    while (value != 0) {
        uint32_t rem = value % base;
        str[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
        value = value / base;
    }
    str[i] = '\0';
    reverse(str, i);
}

void ftoa(float value, char *str, int precision) {
    if (value < 0.0f) {
        *str++ = '-';
        value = -value;
    }
    int ipart = (int)value;
    float fpart = value - (float)ipart;

    char temp[32];
    itoa(ipart, temp, 10);
    strcpy(str, temp);
    str += strlen(temp);

    if (precision > 0) {
        *str++ = '.';
        for (int i = 0; i < precision; i++) {
            fpart *= 10.0f;
            int digit = (int)fpart;
            *str++ = '0' + digit;
            fpart -= (float)digit;
        }
    }
    *str = '\0';
}

int vsnprintf(char *buf, size_t size, const char *fmt, va_list args) {
    if (!buf || size == 0) return 0;
    size_t idx = 0;

    for (size_t i = 0; fmt[i] != '\0'; i++) {
        if (fmt[i] == '%' && fmt[i + 1] != '\0') {
            i++;
            bool left_align = false;
            char pad_char = ' ';
            int min_width = 0;

            // Handle flags
            while (fmt[i] == '-' || fmt[i] == '0') {
                if (fmt[i] == '-') {
                    left_align = true;
                } else if (fmt[i] == '0' && !left_align) {
                    pad_char = '0';
                }
                i++;
            }

            // Handle width
            while (isdigit(fmt[i])) {
                min_width = min_width * 10 + (fmt[i] - '0');
                i++;
            }

            char num_buf[64];
            const char *str_arg = NULL;

            if (fmt[i] == 's') {
                str_arg = va_arg(args, const char *);
                if (!str_arg) str_arg = "(null)";
            } else if (fmt[i] == 'd' || fmt[i] == 'i') {
                int val = va_arg(args, int);
                itoa(val, num_buf, 10);
                str_arg = num_buf;
            } else if (fmt[i] == 'u') {
                uint32_t val = va_arg(args, uint32_t);
                uitoa(val, num_buf, 10);
                str_arg = num_buf;
            } else if (fmt[i] == 'x' || fmt[i] == 'p') {
                uint32_t val = va_arg(args, uint32_t);
                uitoa(val, num_buf, 16);
                str_arg = num_buf;
            } else if (fmt[i] == 'X') {
                uint32_t val = va_arg(args, uint32_t);
                uitoa(val, num_buf, 16);
                for (size_t k = 0; num_buf[k]; k++) {
                    num_buf[k] = toupper(num_buf[k]);
                }
                str_arg = num_buf;
            } else if (fmt[i] == 'c') {
                char c = (char)va_arg(args, int);
                num_buf[0] = c;
                num_buf[1] = '\0';
                str_arg = num_buf;
            } else if (fmt[i] == 'f') {
                double val = va_arg(args, double);
                ftoa((float)val, num_buf, 3);
                str_arg = num_buf;
            } else if (fmt[i] == '%') {
                num_buf[0] = '%';
                num_buf[1] = '\0';
                str_arg = num_buf;
            } else {
                num_buf[0] = fmt[i];
                num_buf[1] = '\0';
                str_arg = num_buf;
            }

            size_t slen = strlen(str_arg);
            if (!left_align) {
                while ((int)slen < min_width && idx + 1 < size) {
                    buf[idx++] = pad_char;
                    min_width--;
                }
            }
            for (size_t s = 0; s < slen && idx + 1 < size; s++) {
                buf[idx++] = str_arg[s];
            }
            if (left_align) {
                while ((int)slen < min_width && idx + 1 < size) {
                    buf[idx++] = ' ';
                    min_width--;
                }
            }
        } else {
            if (idx + 1 < size) {
                buf[idx++] = fmt[i];
            }
        }
    }

    buf[idx] = '\0';
    return (int)idx;
}

int snprintf(char *buf, size_t size, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, size, fmt, args);
    va_end(args);
    return ret;
}

int sprintf(char *buf, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, 4096, fmt, args);
    va_end(args);
    return ret;
}
