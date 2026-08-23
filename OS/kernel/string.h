#ifndef STRING_H
#define STRING_H

#include "types.h"
#include <stdarg.h>

void *memset(void *dest, int val, size_t len);
void *memcpy(void *dest, const void *src, size_t len);
void *memmove(void *dest, const void *src, size_t len);
int   memcmp(const void *s1, const void *s2, size_t n);

size_t strlen(const char *str);
int    strcmp(const char *s1, const char *s2);
int    strncmp(const char *s1, const char *s2, size_t n);
char  *strcpy(char *dest, const char *src);
char  *strncpy(char *dest, const char *src, size_t n);
char  *strcat(char *dest, const char *src);
char  *strncat(char *dest, const char *src, size_t n);
char  *strchr(const char *s, int c);
char  *strstr(const char *haystack, const char *needle);

int   isdigit(int c);
int   isalpha(int c);
int   isalnum(int c);
int   isspace(int c);
int   toupper(int c);
int   tolower(int c);

int   atoi(const char *str);
void  itoa(int value, char *str, int base);
void  uitoa(uint32_t value, char *str, int base);
void  ftoa(float value, char *str, int precision);

int   vsnprintf(char *buf, size_t size, const char *fmt, va_list args);
int   snprintf(char *buf, size_t size, const char *fmt, ...);
int   sprintf(char *buf, const char *fmt, ...);

#endif /* STRING_H */
