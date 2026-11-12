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
    myprintf("dec: %d %d %d %d %d\n", 42, 0, 10, -1, INT_MIN);
    myprintf("hex: %x %x\n", 42, 16);
    myprintf("oct: %o %o\n", 42, 8);
    myprintf("char: %c\n", 42);
    myprintf("percent: %%\n");
    myprintf("invalid format: %z\n");
    myprintf("dangling percent: %\n");

    return 0;
}
