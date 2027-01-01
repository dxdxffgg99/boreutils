/*
 * Copyright (C) 2027 dxdxffgg99
 * SPDX-License-Identifier: RPL-1.5
 *
 * This file is licensed under the Reciprocal Public License 1.5.
 * See the LICENSE file for details.
 */

#include <errno.h>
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

static void close_stdout(void) {
    const int saved_errno = errno;
    const bool write_failed = ferror(stdout) != 0;

    if (fclose(stdout) == 0) {
        if (!write_failed)
            return;
        errno = saved_errno ? saved_errno : EIO;
    }

    perror("echo: write error");
    _Exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {
    if (atexit(close_stdout) != 0) {
        fputs("echo: could not register stdout cleanup\n", stderr);
        return EXIT_FAILURE;
    }

    const char *option = argc == 2 ? argv[1] : "";

    if (strcmp(option, "--help") == 0 || strcmp(option, "-h") == 0) {
        printf(help_message, argv[0]);
    }
    else if (strcmp(option, "--version") == 0 || strcmp(option, "-v") == 0) {
        printf(version_message, MAJOR_VERSION, MINOR_VERSION);
    }
    else {
        const bool no_newline = argc > 1 && strcmp(argv[1], "-n") == 0;
        const int first = no_newline ? 2 : 1;

        for (int i = first; i < argc; i++) {
            if (i > first)
                putchar(' ');
            fputs(argv[i], stdout);
        }

        if (!no_newline)
            putchar('\n');
    }

    return EXIT_SUCCESS;
}
