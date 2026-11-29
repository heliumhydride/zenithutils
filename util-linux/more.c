#define  _XOPEN_SOURCE 500    // strdup()
#include <stdio.h>            // printf(), fprintf(), snprintf(), putchar()
#include <stdbool.h>          // bool, true, false
#include <string.h>           // strcmp(), strdup()
#include <unistd.h>           // read()
#include "../include/util.h"  /* perror2(), shift_args(), da_append(), da_destroy()
                                 getline(), get_termsize(), struct winsize[windows-mingw] */

#ifndef _WIN32 // On Unix
#include <termios.h>          // struct termio, tcgetattr(), tcsetattr()
#endif // !_WIN32

/*  TODOS
        TODO how do we know if stdin is being piped into or not?
        TODO [1] maybe move MORE_SEPARATOR to config.h ?
        TODO [2] windows-mingw supported ? (if not, use conio.h for this)
        TODO [3] more from stdin
        TODO [4] we might be skipping a line when pressing Space
*/

// [1]
#define MORE_SEPARATOR "::::::::::::::"

typedef struct {
    char   **data;
    size_t count;
    size_t capacity;
} da_lines;

void print_usage(const char *program)
{
    fprintf(stderr, "usage: %s [file]", program);
}

void show_progression(size_t i, size_t line_count)
{
    printf(ANSI_INVERT "--More--(%.0f%%)" ANSI_NORM, 100.0 * (float)i / line_count);
    fflush(stdout);
}

int main(int argc, char* argv[])
{
    const char *program = *argv;
    shift_args(&argc, &argv);

    if(argc >= 1 && !strcmp(*argv, "--help")) {
        print_usage(program);
        return 0;
    }

#ifndef _WIN32 // On Unix
    struct termios old_tio, new_tio;
    tcgetattr(STDOUT_FILENO, &old_tio);
    new_tio = old_tio;
    new_tio.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDOUT_FILENO, TCSANOW, &new_tio);
#endif // !_WIN32

    // [3]
    FILE* fp = stdin;
    while(*argv) {
        fp = fopen(*argv, "r");
        if(fp == NULL) {
            char errstring[150] = {0};
            snprintf(errstring, sizeof(errstring), "openning file '%s' failed", *argv);
            perror2(errstring, program);
        }

        if(argc >= 2) {
            puts(MORE_SEPARATOR);
            puts(*argv);
            puts(MORE_SEPARATOR);
        }

        // concatenate the lines into an array
        da_lines lines = {0};
        size_t cap = 0;
        char *line = NULL;
        while(getline(&line, &cap, fp) != -1)
            da_append(&lines, strdup(line));

        struct winsize ws = get_termsize();

        // at first, just print a page
        size_t i = 0; // track the current line, needed for later
        for(; (i < ws.ws_row-1) && (i < lines.count); ++i)
            fputs(lines.data[i], stdout);

        bool quit = false;
        while(i < lines.count && !quit) {
            char buf[2] = {0};
            read(STDIN_FILENO, buf, sizeof(buf)); // [2]
            fputs("\033[2K\r", stdout); /* useful when printing progression over and over again
                                           clear the whole terminal line and
                                           go back to the beginning of it                       */
            switch(buf[0]) {
                case ' ': { // jump a page (or less if EOF)
                    size_t current = i; // track the current track of the current line xd
                    // [4]
                    for(; (i < (ws.ws_row-1 + current)) && (i < lines.count); ++i)
                        fputs(lines.data[i], stdout);
                }   break;
                case '\n': // jump one line
                    fputs(lines.data[i++], stdout);
                    break;
                case 'q':
                    quit = true;
                    break;
            }
            if(!quit && i < lines.count) show_progression(i, lines.count);
            /*          ^^^^^^^^^^^^^^^
                fun fact: more doesn't print the file progression at EOF, don't do that here either  */
        }

        if(fp != stdin)  fclose(fp);
        for(size_t i = 0; i < lines.count; ++i)
            free(lines.data[i]);
        da_destroy(&lines);
        shift_args(&argc, &argv);
    }
#ifndef _WIN32 // On Unix
    tcsetattr(STDOUT_FILENO, TCSANOW, &old_tio);
#endif

    putchar('\n');
    return 0;
}
