/*
 * Copyright (C) 2027 dxdxffgg99
 * SPDX-License-Identifier: RPL-1.5
 *
 * This file is licensed under the Reciprocal Public License 1.5.
 * See the LICENSE file for details.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAJOR_VERSION 0
#define MINOR_VERSION 1

#define HELP_MESSAGE                                                           \
    "Usage: %s [OPTION] [--] [STRING]...\n"                                    \
    "Repeatedly output a line with all specified STRING(s), or 'y'.\n"         \
    "\n"                                                                       \
    "  --help, -h      display this help and exit\n"                           \
    "  --version, -v   output version information and exit\n"                  \
    "  --              treat remaining arguments as strings\n"                 \
    "\n"

#define VERSION_MESSAGE                                                        \
    "yes (boreutils) %d.%d\n"                                                  \
    "Copyright (C) 2027 dxdxffg\n"                                             \
    "License RPL-1.5: Reciprocal Public License 1.5.\n"

int main(int argc, char *argv[]) {
    for (int argidx = 1; argidx < argc; argidx++) {
        if (strcmp(argv[argidx], "--") == 0) {
            memmove(argv + argidx, argv + argidx + 1,
                    (size_t)(argc - argidx) * sizeof *argv);
            argc--;
            break;
        }

        int written;
        if (!(strcmp(argv[argidx], "--help") && strcmp(argv[argidx], "-h"))) {
            written = printf(HELP_MESSAGE, argv[0]);
        }
        else if (!(strcmp(argv[argidx], "--version") &&
                   strcmp(argv[argidx], "-v"))) {
            written = printf(VERSION_MESSAGE, MAJOR_VERSION, MINOR_VERSION);
        }
        else if (strncmp(argv[argidx], "--", 2) == 0) {
            fprintf(stderr,
                    "%s: Unknown option '%s'\n"
                    "Try '%s --help' for more information.\n",
                    argv[0], argv[argidx], argv[0]);
            return EXIT_FAILURE;
        }
        else {
            continue;
        }

        if (written < 0 || fflush(stdout) == EOF) {
            perror("yes: write error");
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }

    for (;;) {
        if (argc <= 1) {
            if (puts("y") == EOF)
                return EXIT_FAILURE;
            continue;
        }

        for (int i = 1; i < argc; i++) {
            if (printf("%s%c", argv[i], i == argc - 1 ? '\n' : ' ') < 0)
                return EXIT_FAILURE;
        }
    }
}
