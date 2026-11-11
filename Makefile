CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2

myprintf: main.c myprintf.c myprintf.h
	$(CC) $(CFLAGS) main.c myprintf.c -o myprintf

clean:
	rm -f myprintf
