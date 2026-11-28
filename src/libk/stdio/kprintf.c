/* Copyright (c) 2026 Mason Maday */

#include <stdio.h>
#include <kernel/serial.h>
#include <stdint.h>

static void emit_char(void (*putc_fn)(char), char c, int* count) {
    putc_fn(c);
    (*count)++;
}

static void print_uint(void (*putc_fn)(char), uint64_t val, int base, bool uppercase, int* count) {
    const char* digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
    char buf[32];
    int i = 0;

    if (val == 0) {
        emit_char(putc_fn, '0', count);
        return;
    }

    while (val > 0 && i < (int)sizeof(buf)) {
        buf[i++] = digits[val % (uint64_t)base];
        val /= (uint64_t)base;
    }

    while (i > 0) {
        emit_char(putc_fn, buf[--i], count);
    }
}

static void print_int(void (*putc_fn)(char), int64_t val, int* count) {
    uint64_t mag;
    if (val < 0) {
        emit_char(putc_fn, '-', count);
        mag = (uint64_t)(-(val + 1)) + 1ULL;
    } else {
        mag = (uint64_t)val;
    }
    print_uint(putc_fn, mag, 10, false, count);
}

int kvprintf(void (*putc_fn)(char), const char* restrict fmt, va_list args) {
    int count = 0;
    if (!putc_fn || !fmt) {
        return 0;
    }

    for (size_t i = 0; fmt[i] != '\0'; i++) {
        if (fmt[i] != '%') {
            emit_char(putc_fn, fmt[i], &count);
            continue;
        }

        i++;
        if (fmt[i] == '\0') {
            break;
        }

        int long_count = 0;
        while (fmt[i] == 'l') {
            long_count++;
            i++;
        }

        switch (fmt[i]) {
            case '%':
                emit_char(putc_fn, '%', &count);
                break;
            case 'c': {
                char c = (char)va_arg(args, int);
                emit_char(putc_fn, c, &count);
                break;
            }
            case 's': {
                const char* s = va_arg(args, const char*);
                if (!s) {
                    s = "(null)";
                }
                for (size_t j = 0; s[j] != '\0'; j++) {
                    emit_char(putc_fn, s[j], &count);
                }
                break;
            }
            case 'd':
            case 'i': {
                int64_t v = (long_count >= 2) ? (int64_t)va_arg(args, long long)
                          : (long_count == 1) ? (int64_t)va_arg(args, long)
                                              : (int64_t)va_arg(args, int);
                print_int(putc_fn, v, &count);
                break;
            }
            case 'u': {
                uint64_t v = (long_count >= 2) ? (uint64_t)va_arg(args, unsigned long long)
                           : (long_count == 1) ? (uint64_t)va_arg(args, unsigned long)
                                               : (uint64_t)va_arg(args, unsigned int);
                print_uint(putc_fn, v, 10, false, &count);
                break;
            }
            case 'x':
            case 'X': {
                bool upper = (fmt[i] == 'X');
                uint64_t v = (long_count >= 2) ? (uint64_t)va_arg(args, unsigned long long)
                           : (long_count == 1) ? (uint64_t)va_arg(args, unsigned long)
                                               : (uint64_t)va_arg(args, unsigned int);
                print_uint(putc_fn, v, 16, upper, &count);
                break;
            }
            case 'p': {
                uintptr_t ptr = (uintptr_t)va_arg(args, void*);
                emit_char(putc_fn, '0', &count);
                emit_char(putc_fn, 'x', &count);
                print_uint(putc_fn, (uint64_t)ptr, 16, false, &count);
                break;
            }
            default:
                emit_char(putc_fn, '%', &count);
                emit_char(putc_fn, fmt[i], &count);
                break;
        }
    }

    return count;
}

int kprintf(const char* restrict fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int written = kvprintf(serial_putc, fmt, args);
    va_end(args);
    return written;
}
