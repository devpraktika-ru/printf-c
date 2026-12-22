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
