/*
 * Copyright (C) 2027 dxdxffgg99
 * SPDX-License-Identifier: RPL-1.5
 *
 * This file is licensed under the Reciprocal Public License 1.5.
 * See the LICENSE file for details.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAJOR_VERSION 0
#define MINOR_VERSION 1

#define HELP_MESSAGE                                                           \
    "Usage: %s [OPTION]... [STRING]...\n"                                      \
    "Echo the STRING(s) to standard output.\n"                                 \
    "\n"                                                                       \
    "  -n             do not output the trailing newline\n"                    \
    "  --help, -h     display this help and exit\n"                            \
    "  --version, -v  output version information and exit\n"

#define VERSION_MESSAGE                                                        \
    "echo (boreutils) %d.%d\n"                                                 \
    "Copyright (C) 2027 dxdxffgg99\n"                                          \
    "License RPL-1.5: Reciprocal Public License 1.5.\n"

int main(int argc, char *argv[]) {
    if (argc == 2 && (!strcmp(argv[1], "--help") || !strcmp(argv[1], "-h"))) {
        if (printf(HELP_MESSAGE, argv[0]) < 0)
            goto write_error;
    }
    else if (argc == 2 &&
             (!strcmp(argv[1], "--version") || !strcmp(argv[1], "-v"))) {
        if (printf(VERSION_MESSAGE, MAJOR_VERSION, MINOR_VERSION) < 0)
            goto write_error;
    }
    else {
        const bool newline = argc <= 1 || strcmp(argv[1], "-n") != 0;
        for (int i = newline ? 1 : 2; i < argc; i++) {
            if (printf("%s%s", argv[i], i + 1 < argc ? " " : "") < 0)
                goto write_error;
        }
        if (newline && putchar('\n') == EOF)
            goto write_error;
    }

    if (fflush(stdout) == EOF)
        goto write_error;
    return EXIT_SUCCESS;

write_error:
    perror("echo: write error");
    return EXIT_FAILURE;
}
