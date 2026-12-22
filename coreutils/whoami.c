#define _XOPEN_SOURCE 500     // strdup()
#include <stdio.h>            // puts(), fprintf()
#include <string.h>           // strcmp(), strdup()
#include <stdlib.h>           // free()
#include "../include/util.h"  // print_error(), shift_args()
#include "../config.h"        // MAX_USERNAME

#ifdef _WIN32
#include <windows.h> // GetUserName() (with a captial N !)
#else // On Unix
#include <pwd.h>     // getpwuid(), geteuid()
#endif // ?_WIN32

void print_usage(const char* program) {
    fprintf(stderr, "usage: %s\n", program);
}

// TODO factor this function into libutil
char* get_username(void)
{
#ifdef _WIN32
    char username[MAX_USERNAME];
    DWORD bufsize = MAX_USERNAME;
    if(GetUserName(username, &bufsize)) return strdup(username);
#else // On Unix
    struct passwd *pw = getpwuid(geteuid());
    if(pw) return strdup(pw->pw_name);
#endif // ?_WIN32
    return NULL;
}

int main(int argc, char* argv[])
{
    const char *program = argv[0];
    shift_args(&argc, &argv);

    if(argc > 0 && !strcmp(*argv, "--help")) {
        print_usage(program);
        return 0;
    }

    char *username = get_username();
    if(username == NULL) {
        print_error("%s: getting username failed", program);
        return 1;
    }
    puts(username);
    free(username);
    return 0;
}
