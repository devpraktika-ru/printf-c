#include "myprintf.h"
#include <stdarg.h>
#include <stdio.h>

static int print_char(int c)
{
    putchar(c);
    return 1;
}

static int print_string(const char *s)
{
    int count = 0;
    if (s == NULL)
        s = "(null)";
    
    while (*s) {
        count += print_char(*s++);
    }

    return count;
}

static int print_unsigned(unsigned value, unsigned base)
{
    int count = 0;

    if (value >= base)
        count = print_unsigned(value / base, base);
    
    return count + print_char("0123456789abcdef"[value % base]);
}

static int print_signed(int value)
{
    if (value < 0)
        return print_char('-') + print_unsigned(0u - (unsigned)value, 10);

    return print_unsigned(value, 10);
}


int myprintf(const char *format, ...)
{
    va_list ap;
    va_start(ap, format);
    int count = 0;

    while (*format) {
        if (*format != '%') {
            count += print_char(*format++);
            continue;
        }

        format++;
        if (*format == '\0')
            break;

        switch (*format++) {
            case 'd':
                count += print_signed(va_arg(ap, int));
                break;
            case 'o':
                count += print_unsigned(va_arg(ap, unsigned), 8);
                break;
            case 'x':
                count += print_unsigned(va_arg(ap, unsigned), 16);
                break;
            case 'c':
                count += print_char(va_arg(ap, int));
                break;
            case 's':
                count += print_string(va_arg(ap, const char *));
                break;
            case '%':
                count += print_char('%');
                break;
            default:
                // unknown specifier
                break;
        }
    }

    va_end(ap);
    return count;
}