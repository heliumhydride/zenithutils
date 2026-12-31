#include <stdio.h>           // fprintf(), printf(), snprintf(), fseek(), fopen(), fclose(), fgetc(), fputc(), SEEK_*
#include <stdlib.h>          // strtol()
#include <getopt.h>          // getopt(), optind, optopt, optarg
#include <sodium.h>          // sodium_init(), randombytes_random()
#include <unistd.h>          // unlink()
#include "../include/util.h" // print_error(), perror2(), shift_args()

void print_usage(const char* program)
{
    fprintf(stderr, "usage: %s [-n iterations] [-vzu] file\n", program);
}

int main(int argc, char* argv[])
{
    const char* program = argv[0];
    if(argc > 0 && !strcmp(*argv, "--help")) {
        print_usage(program);
        return 0;
    }

    int zflag = 0; // zero the file contents after shredding
    int uflag = 0; // remove (unlink) the file after shredding
    int vflag = 0; // verbose mode
    long n_iterations = 3;

    char* endptr = NULL;
    int opt;
    while((opt = getopt(argc, argv, ":n:vzu")) != -1) {
        switch(opt) {
            case 'n':
                n_iterations = strtol(optarg, &endptr, 10);
                if(optarg == endptr || n_iterations < 0) {
                    print_error("%s: %s is not a positive integer", program, optarg);
                    return 1;
                }
                break;
            case 'u':
                uflag = 1;
                break;
            case 'z':
                zflag = 1;
                break;
            case 'v':
                vflag = 1;
                break;
            case '?':
                print_error("%s: option error: unknown option '-%c'", program, optopt);
                print_usage(program);
                return 1;
                break;
            case ':':
                print_error("%s: option '-%c' requires an argument", program, optopt);
                print_usage(program);
                return 1;
                break;
        }
    }

    argc -= optind;
    argv += optind;
    if(argc == 0) {
        print_usage(program);
        return 1;
    }

    if(sodium_init() < 0) {
        print_error("%s: libsodium sodium_init() failed", program);
        return 1;
    }

    while(*argv) {
        FILE* fp = fopen(*argv, "r+");
        if(fp == NULL) {
            char errstring[150] = {0};
            snprintf(errstring, sizeof(errstring), "could not open file %s", *argv);
            perror2(errstring, program);
            return 1;
        }

        for(long i = 0; i < n_iterations; i++) {
            int c;
            if(vflag) {
                printf("%s: %s: pass %ld/%ld (random)\n",
                        program, *argv, i, n_iterations+zflag);
            }
            while((c = fgetc(fp)) != EOF) {
                fseek(fp, -1L, SEEK_CUR); // we just fgetc()'ed, which goes forward 1 character, so go back to write over it
                fputc(randombytes_random(), fp);
            }
            fseek(fp, 0L, SEEK_SET);
        }

        if(zflag) {
            if(vflag) {
                printf("%s: %s: pass %ld/%ld (zero)\n", program, *argv,
                       n_iterations+zflag, n_iterations+zflag);
            }
            int c;
            while((c = fgetc(fp)) != EOF) {
                fseek(fp, -1L, SEEK_CUR);
                fputc(0x00, fp);
            }
            fseek(fp, 0L, SEEK_SET);
        }

        fclose(fp);
        /* TODO rename the file with zeroes over and over again
           like so:
           /tmp/test -> /tmp/0000
           /tmp/test -> /tmp/000
           /tmp/test -> /tmp/00
           /tmp/test -> /tmp/0
           /tmp/test: removed                                   */
        if(uflag) {
            if(unlink(*argv) == -1) {
                char errstring[150] = {0};
                snprintf(errstring, sizeof(errstring), "'%s': could not remove file", *argv);
                perror2(errstring, program);
                return 1;
            }
            if(vflag) printf("%s: %s: removed\n", program, *argv);
        }
        shift_args(&argc, &argv);
    }
    return 0;
}
