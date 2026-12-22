# Пишем функцию printf

* [README в формате PDF](https://github.com/user-attachments/files/34880040/printf_c.pdf)
* [Слайды](https://github.com/user-attachments/files/34880052/printf_c.pdf)

## Шаг 1

1. Создаём каталог **printf** и переходим в него:
   ```bash
   mkdir printf
   cd printf
   ```
1. Создаём **Makefile**:
   ```Makefile
   CC = gcc
   CFLAGS = -Wall -Wextra -std=c11 -O2

   myprintf: main.c myprintf.c myprintf.h
       $(CC) $(CFLAGS) main.c myprintf.c -o myprintf

   clean:
       rm -f myprintf
   ```
1. Создаём **myprintf.h**:
   ```c
   #ifndef MYPRINTF_H
   #define MYPRINTF_H

   int myprintf(const char *format, ...);

   #endif // MYPRINTF_H
   ```
1. Описываем основные сценарии использования в **main.c**:
   ```c
   #include "myprintf.h"
   #include <limits.h>
   
   int main(int argc, const char **argv)
   {
       const char *name;
   
       if (argc > 1)
           name = argv[1];
       else 
           name = "Anonymous";
   
       myprintf("Hello, %s!\n", name);
       myprintf("signed dec: %d %d %d %d\n", 42, 0, 10, -1);
       myprintf("INT_MIN: %d\n", INT_MIN);
       myprintf("unsigned dec: %u %u\n", 42, 10);
       myprintf("hex: %x %x\n", 42, 16);
       myprintf("oct: %o %o\n", 42, 8);
       myprintf("char: %c\n", 42);
       myprintf("percent: %%\n");
       myprintf("invalid format: %z\n");
       myprintf("dangling percent: %");
   
       return 0;
   }
   ```

## Шаг 2

1. Создаём файл **myprintf.c**:
   ```c
   #include "myprintf.h"
   #include <stdarg.h>
   #include <stdio.h>
   
   int myprintf(const char *format, ...)
   {
       va_list ap;
       int count = 0;
       va_start(ap, format);
   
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
               case 'u':
                   count += print_unsigned(va_arg(ap, unsigned), 10);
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
   ```
1. Перед функцией `myprintf()` вставляем функции печати.
   Ключевое слово `static` скрывает их в текущем модуле.
   Функция `print_unsigned()` выполняется рекурсивно, за счёт чего печатает цифры числа в прямом порядке, несмотря на то, что вычисляются они в обратном.
   ```c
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
       
       while (*s)
           count += print_char(*s++);
   
       return count;
   }
   
   static int print_unsigned(unsigned value, unsigned    base)
   {
       int count = 0;
   
       if (value >= base)
           count = print_unsigned(value / base, base);
       
       return count + print_char("0123456789abcdef"   [value % base]);
   }
   
   static int print_signed(int value)
   {
       if (value < 0)
           return print_char('-') + print_unsigned(0u    - (unsigned)value, 10);
   
       return print_unsigned(value, 10);
   }
   ```

## Шаг 3

1. Добавляем буфер.
   Заголовок `<stdio.h>` больше не нужен, вместо него используем **errno.h**, **setjmp.h**, **stddef.h** и **unistd.h**:
   ```c
   #include "myprintf.h"
   #include <stdarg.h>
   #include <stddef.h>
   #include <unistd.h>
   #include <setjmp.h>
   #include <errno.h>
   ```
   Для начала создаём структуру для хранения переменных печати.
   Поле `env` хранит точку возврата для `longjmp()`, которым мы выйдем из функции при ошибке записи:
   ```c
   #define BUFFER_SIZE 4096
   struct out {
       char buffer[BUFFER_SIZE];
       size_t len;
       int count;
       jmp_buf env;
   };
   ```
1. «Сброс» буфера (печать всего, что готово к печати).
   Используем системный вызов `write()` из POSIX.
   Он может записать только часть данных, поэтому вызываем его в цикле.
   Если вызов прерван сигналом (`EINTR`), повторяем его.
   При любой другой ошибке делаем `longjmp()` в `myprintf()`:
   ```c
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
   ```
1. Переписываем `myprintf()`.
   Сразу после `va_start()` вызываем `setjmp()`.
   Он возвращает 0 при обычном вызове и ненулевое значение, когда в `flush()` произошёл `longjmp()`.
   В этом случае освобождаем `va_list` и возвращаем -1:
   ```c
   int myprintf(const char *format, ...)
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
   ```
1. Переписываем функции `print_char()` и `print_string()`:
   ```c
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
   ```
1. Пишем `print_digits()`:
   ```c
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
   ```
1. Вычисляем длину десятичной записи.
   Функцию `bit_width()` при наличии флагов `-std=c11 -O2` компилятор превращает в машинную инструкцию `BSR`, `LZCNT` (если процессор поддерживает набор инструкций ABM/BMI1) или `CLZ` (если речь идёт об ARM64).
   ```c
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
   ```
1. Пишем `print_oct()`, `print_hex()` и `print_signed()`:
   ```c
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
   ```

## Сборка под Windows

Код шага 3 рассчитан на POSIX.
Под WSL, Cygwin, MSYS2 и MinGW-w64 он собирается без изменений.
У MSVC нет заголовка `<unistd.h>`, а функция `write()` называется `_write()` и объявлена в `<io.h>`.
Чтобы собрать проект и там, заменяем в **myprintf.c** строку `#include <unistd.h>` на:
```c
#ifdef _WIN32
  #include <io.h>
  #define write _write
  #define STDOUT_FILENO 1
  typedef int ssize_t;
#else
  #include <unistd.h>
#endif
```

Здесь `typedef int ssize_t` нужен, потому что в MSVC тип `ssize_t` не определён.
Под MinGW-w64 этот блок тоже сработает, но не обязателен.
