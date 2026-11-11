#include "myprintf.h"
#include <stdarg.h>
#include <stdio.h>

#define BUFFER_SIZE 256
struct out {
    int count;
    int failed;
    size_t len;
    char buffer[BUFFER_SIZE];
};

static void flush(struct out *o)
{
    if (!o->failed && o->len > 0) {
        if (fwrite(o->buffer, sizeof(char), o->len, stdout) < o->len)
            o->failed = 1;
    }

    o->len = 0;
}

static void print_char(struct out *o, char c)
{
    if (o->len == BUFFER_SIZE)
        flush(o);

    o->buffer[o->len++] = c;
    o->count++;
}

static void print_string(struct out *o, const char *s)
{
    if (s == NULL)
        s = "(null)";
    
    while (*s) {
        print_char(o, *s++);
    }
}

static const char digits[] = "0123456789abcdef";

static const unsigned pow10[] = {
    0u, 10u, 100u, 1000u, 10000u, 100000u,
    1000000u, 10000000u, 100000000u, 1000000000u
};

static unsigned bit_width(unsigned v)
{
    unsigned n = 1;
    while (v >>= 1)
        n++;
    return n;
}

/* Записывает value в системе base, зная заранее, что в нём ровно chars цифр. */
static void print_digits(struct out *o, unsigned value, unsigned base, size_t chars)
{
    if (o->len + chars > BUFFER_SIZE)
        flush(o);

    char *current = o->buffer + o->len + chars - 1;

    do {
        *current-- = digits[value % base];
        value /= base;
    } while (value > 0);

    o->len += chars;
    o->count += (int)chars;
}

static void print_dec(struct out *o, unsigned value)
{
    size_t chars = bit_width(value) * 1233 / 4096;
    chars += (value >= pow10[chars]);
    print_digits(o, value, 10, chars);
}

static void print_oct(struct out *o, unsigned value)
{
    print_digits(o, value, 8, (bit_width(value) + 2) / 3);
}

static void print_hex(struct out *o, unsigned value)
{
    print_digits(o, value, 16, (bit_width(value) + 3) / 4);
}

static void print_signed(struct out *o, int value)
{
    if (value < 0) {
        print_char(o, '-');
        print_dec(o, 0u - (unsigned)value);
        return;
    }

    print_dec(o, (unsigned)value);
}


int myprintf(const char *format, ...)
{
    struct out o = { 0 };
    va_list ap;
    va_start(ap, format);

    while (*format) {
        if (*format != '%') {
            print_char(&o, *format++);
            continue;
        }

        format++;
        if (*format == '\0')
            break;

        switch (*format++) {
            case 'd':
                print_signed(&o, va_arg(ap, int));
                break;
            case 'o':
                print_oct(&o, va_arg(ap, unsigned));
                break;
            case 'x':
                print_hex(&o, va_arg(ap, unsigned));
                break;
            case 'c':
                print_char(&o, va_arg(ap, int));
                break;
            case 's':
                print_string(&o, va_arg(ap, const char *));
                break;
            case '%':
                print_char(&o, '%');
                break;
            default:
                // unknown specifier
                break;
        }
    }

    va_end(ap);
    flush(&o);
    return o.failed ? -1 : o.count;
}