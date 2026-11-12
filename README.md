# Пишем функцию printf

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
       myprintf("dec: %d %d %d %d %d\n", 42, 0,    10, -1, INT_MIN);
       myprintf("hex: %x %x\n", 42, 16);
       myprintf("oct: %o %o\n", 42, 8);
       myprintf("char: %c\n", 42);
       myprintf("percent: %%\n");
       myprintf("invalid format: %z\n");
       myprintf("dangling percent: %\n");
   
       return 0;
   }
   ```