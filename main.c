#include "myprintf.h"
#include <limits.h>

int main(int argc, const char **argv)
{
    const char *name;

    if (argc > 1)
        name = argv[1];
    else 
        name = "Unknown";

    myprintf("Hello, %s!\n", name);
    myprintf("dec: %d\n", 42);
    myprintf("dec 2: %d %d %d %d\n", 0, 10, -1, INT_MIN);
    myprintf("hex: %x\n", 42);
    myprintf("oct: %o\n", 42);
    myprintf("hex & oct: %x %o\n", 16, 8);
    myprintf("char: %c\n", 42);
    myprintf("percent: %%\n");

    return 0;
}
