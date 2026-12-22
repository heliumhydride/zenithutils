#define _POSIX_C_SOURCE 199506L // getlogin_r()
#include <stdio.h>              // puts()
#include "../include/util.h"    // shift_args(), perror2()
#include "../config.h"          // MAX_USERNAME

#ifdef _WIN32
#include <windows.h> // GetUserName()
#else // On Unix
#include <unistd.h>  // getlogin_r()
#endif // ?_WIN32

void print_usage(const char *program)
{
    fprintf(stderr, "usage: %s\n", program);
}

int main(int argc, char *argv[])
{
    const char *program = *argv;
    shift_args(&argc, &argv);
    if(argc > 0 && !strcmp(*argv, "--help")) {
        print_usage(program);
        return 0;
    }

    char logname[MAX_USERNAME];
#ifdef _WIN32
    DWORD bufsize = MAX_USERNAME;
    if(GetUserName(logname, &bufsize) == 0) {
        print_error("%s: getting username failed\n", program);
        return 1;
    }
#else // On Unix
    if(getlogin_r(logname, MAX_USERNAME)) {
        perror2(NULL, program);
        return 1;
    }
#endif // ?_WIN32

    puts(logname);
    return 0;
}
