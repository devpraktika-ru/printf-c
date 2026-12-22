#include "myprintf.h"
#include <stdarg.h>
#include <stddef.h>
#include <unistd.h>
#include <setjmp.h>
#include <errno.h>

#define BUFFER_SIZE 4096
struct out {
    char buffer[BUFFER_SIZE];
    size_t len;
    int count;
    jmp_buf env;
};

static void flush(struct out *o)
{
    size_t written = 0;

    while (written < o->len) {
        ssize_t n = write(STDOUT_FILENO, o->buffer + written, o->len - written);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            longjmp(o->env, 1);
        }
        written += (size_t)n;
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

static void print_digits(struct out *o, unsigned value, unsigned base, size_t len)
{
    if (o->len + len > BUFFER_SIZE)
        flush(o);

    char *current = o->buffer + o->len + len - 1;

    do {
        *current-- = digits[value % base];
        value /= base;
    } while (value > 0);

    o->len += len;
    o->count += (int)len;
}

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

static void print_dec(struct out *o, unsigned value)
{
    size_t len = bit_width(value) * 1233 / 4096;
    len += (value >= pow10[len]);
    print_digits(o, value, 10, len);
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

int myprintf(const char* format, ...)
{
    struct out o = { 0 };
    va_list ap;
    va_start(ap, format);
    if (setjmp(o.env) != 0) {
        va_end(ap);
        return -1;
    }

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
            case 'u':
                print_dec(&o, va_arg(ap, unsigned));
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
    return o.count;
}
