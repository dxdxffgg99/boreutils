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

static const char help_message[] =
    "Usage: %s [OPTION]... [STRING]...\n"
    "Echo the STRING(s) to standard output.\n"
    "\n"
    "  -n             do not output the trailing newline\n"
    "  --help, -h     display this help and exit\n"
    "  --version, -v  output version information and exit\n";

static const char version_message[] =
    "echo (boreutils) %d.%d\n"
    "Copyright (C) 2027 dxdxffgg99\n"
    "License RPL-1.5: Reciprocal Public License 1.5.\n";

int main(int argc, char *argv[]) {
    const char *option = argc == 2 ? argv[1] : "";
    bool written;

    if (strcmp(option, "--help") == 0 || strcmp(option, "-h") == 0) {
        written = printf(help_message, argv[0]) >= 0;
    } else if (strcmp(option, "--version") == 0 || strcmp(option, "-v") == 0) {
        written = printf(version_message, MAJOR_VERSION, MINOR_VERSION) >= 0;
    } else {
        const bool no_newline = argc > 1 && strcmp(argv[1], "-n") == 0;
        const int first = no_newline ? 2 : 1;
        written = true;

        for (int i = first; i < argc; i++) {
            if ((i > first && putchar(' ') == EOF) ||
                fputs(argv[i], stdout) == EOF) {
                written = false;
                break;
            }
        }

        if (written && !no_newline)
            written = putchar('\n') != EOF;
    }

    if (!written || fflush(stdout) == EOF) {
        perror("echo: write error");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
