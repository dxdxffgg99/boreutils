/*
 * Copyright (C) 2027 dxdxffgg99
 * SPDX-License-Identifier: RPL-1.5
 *
 * This file is licensed under the Reciprocal Public License 1.5.
 * See the LICENSE file for details.
 */

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <locale.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define MAJOR_VERSION 0
#define MINOR_VERSION 1

static const char help_message[] =
    "Usage: %s FORMAT [ARGUMENT]...\n"
    "  or:  %s OPTION\n"
    "Print ARGUMENT(s) according to FORMAT.\n"
    "\n"
    "  --help, -h     display this help and exit\n"
    "  --version, -v  output version information and exit\n"
    "\n"
    "Use * for width or precision read from the next argument.\n"
    "  %%b          interpret backslash escapes in an argument\n"
    "  %%q          quote an argument for reuse as shell input\n"
    "  %%lc, %%ls    format wide text using the current locale\n"
    "  \\xHH, \\NNN  output a byte using hex (1-2) or octal (1-3) digits\n";

static const char version_message[] =
    "printf (boreutils) %d.%d\n"
    "Copyright (C) 2027 dxdxffgg99\n"
    "License RPL-1.5: Reciprocal Public License 1.5.\n";

enum {
    FLAG_LEFT = 1 << 0,
    FLAG_PLUS = 1 << 1,
    FLAG_SPACE = 1 << 2,
    FLAG_ZERO = 1 << 3,
    FLAG_ALT = 1 << 4
};

typedef enum {
    LEN_NONE,
    LEN_HH,
    LEN_H,
    LEN_L,
    LEN_LL,
    LEN_J,
    LEN_Z,
    LEN_T,
    LEN_CAP_L
} length_t;

static void close_stdout(void) {
    const int saved_errno = errno;
    const bool write_failed = ferror(stdout) != 0;

    if (fclose(stdout) == 0) {
        if (!write_failed)
            return;

        errno = saved_errno ? saved_errno : EIO;
    }

    perror("printf: write error");
    _Exit(EXIT_FAILURE);
}

static int parse_number(const char **fmt) {
    char *end;
    errno = 0;

    if (**fmt < '0' || **fmt > '9')
        return 0;

    long value = strtol(*fmt, &end, 10);

    if (errno == ERANGE || value > INT_MAX)
        return -1;

    *fmt = end;
    return (int)value;
}

static unsigned parse_flags(const char **fmt) {
    unsigned flags = 0;

    for (;;) {
        switch (**fmt) {
        case '-':
            flags |= FLAG_LEFT;
            break;
        case '+':
            flags |= FLAG_PLUS;
            break;
        case ' ':
            flags |= FLAG_SPACE;
            break;
        case '0':
            flags |= FLAG_ZERO;
            break;
        case '#':
            flags |= FLAG_ALT;
            break;
        default:
            return flags;
        }

        (*fmt)++;
    }
}

static length_t parse_length(const char **fmt) {
    switch (**fmt) {
    case 'h':
        (*fmt)++;

        if (**fmt == 'h') {
            (*fmt)++;
            return LEN_HH;
        }

        return LEN_H;

    case 'l':
        (*fmt)++;

        if (**fmt == 'l') {
            (*fmt)++;
            return LEN_LL;
        }

        return LEN_L;

    case 'j':
        (*fmt)++;
        return LEN_J;
    case 'z':
        (*fmt)++;
        return LEN_Z;
    case 't':
        (*fmt)++;
        return LEN_T;
    case 'L':
        (*fmt)++;
        return LEN_CAP_L;
    default:
        return LEN_NONE;
    }
}

static bool parse_signed(const char *arg, intmax_t *value) {
    char *end;
    errno = 0;

    *value = strtoimax(arg, &end, 0);

    if (errno == ERANGE || end == arg || *end != '\0') {
        fprintf(stderr, "printf: %s: invalid integer\n", arg);
        return false;
    }

    return true;
}

static bool parse_dynamic_number(char ***arg, int *number) {
    intmax_t value = 0;

    if (**arg) {
        const char *operand = *(*arg)++;

        if (!parse_signed(operand, &value))
            return false;

        if (value < INT_MIN || value > INT_MAX) {
            fprintf(stderr, "printf: %s: width or precision out of range\n",
                    operand);
            return false;
        }
    }

    *number = (int)value;
    return true;
}

static bool parse_unsigned(const char *arg, uintmax_t *value) {
    char *end;
    errno = 0;

    *value = strtoumax(arg, &end, 0);

    if (errno == ERANGE || end == arg || *end != '\0') {
        fprintf(stderr, "printf: %s: invalid integer\n", arg);
        return false;
    }

    return true;
}

static bool parse_float(const char *arg, long double *value) {
    char *end;
    errno = 0;

    *value = strtold(arg, &end);

    if (errno == ERANGE || end == arg || *end != '\0') {
        fprintf(stderr, "printf: %s: invalid floating-point number\n", arg);
        return false;
    }

    return true;
}

static intmax_t cast_signed(intmax_t value, length_t length) {
    switch (length) {
    case LEN_HH:
        return (signed char)value;
    case LEN_H:
        return (short)value;
    case LEN_L:
        return (long)value;
    case LEN_LL:
        return (long long)value;
    case LEN_J:
        return value;
    case LEN_T:
        return (ptrdiff_t)value;
    case LEN_NONE:
        return (int)value;
    default:
        return value;
    }
}

static uintmax_t cast_unsigned(uintmax_t value, length_t length) {
    switch (length) {
    case LEN_HH:
        return (unsigned char)value;
    case LEN_H:
        return (unsigned short)value;
    case LEN_L:
        return (unsigned long)value;
    case LEN_LL:
        return (unsigned long long)value;
    case LEN_J:
        return value;
    case LEN_Z:
        return (size_t)value;
    case LEN_NONE:
        return (unsigned int)value;
    default:
        return value;
    }
}

enum { ESCAPE_STOP = -1, ESCAPE_ERROR = -2 };

static int hex_digit(unsigned char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/* Read one byte after a backslash, or return a control result. */
static int read_escape(const char **text, bool in_argument) {
    const char *p = *text;
    unsigned char c = *p;

    if (c == 'x') {
        int digit = hex_digit(*++p);

        if (digit < 0) {
            fputs("printf: missing hexadecimal number in escape\n", stderr);
            return ESCAPE_ERROR;
        }

        unsigned int value = (unsigned int)digit;
        digit = hex_digit(*++p);

        if (digit >= 0) {
            value = value * 16 + (unsigned int)digit;
            p++;
        }

        *text = p;
        return (unsigned char)value;
    }

    if (c >= '0' && c <= '7') {
        /* In %b, a leading zero may introduce three more octal digits. */
        if (in_argument && c == '0')
            p++;

        unsigned int value = 0;

        for (int i = 0; i < 3 && *p >= '0' && *p <= '7'; i++)
            value = value * 8 + (unsigned int)(*p++ - '0');

        *text = p;
        return (unsigned char)value;
    }

    switch (c) {
    case 'a':
        c = '\a';
        break;
    case 'b':
        c = '\b';
        break;
    case 'e':
        c = 27;
        break;
    case 'f':
        c = '\f';
        break;
    case 'n':
        c = '\n';
        break;
    case 'r':
        c = '\r';
        break;
    case 't':
        c = '\t';
        break;
    case 'v':
        c = '\v';
        break;
    case '\\':
    case '"':
    case '\'':
        break;
    case 'c':
        return ESCAPE_STOP;
    default:
        return '\\';
    }

    *text = p + 1;
    return c;
}

static int print_escaped(const char *text) {
    while (*text) {
        int c = (unsigned char)*text++;

        if (c == '\\')
            c = read_escape(&text, true);
        if (c < 0)
            return c;

        putchar(c);
    }

    return 0;
}

static void print_quoted(const char *text) {
    static const char shell_safe[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNO"
                                     "PQRSTUVWXYZ0123456789_@%+,-./:";

    if (*text && text[strspn(text, shell_safe)] == '\0') {
        fputs(text, stdout);
        return;
    }

    putchar('\'');
    for (; *text; text++) {
        if (*text == '\'')
            fputs("'\\''", stdout);
        else
            putchar((unsigned char)*text);
    }
    putchar('\'');
}

static bool print_wide(const char *format, char specifier, int width,
                       int precision, const char *text) {
    mbstate_t state = {0};

    if (specifier == 'c') {
        wchar_t value;
        size_t size = mbrtowc(&value, text, strlen(text) + 1, &state);

        if (size == (size_t)-1 || size == (size_t)-2)
            goto invalid_multibyte;

        printf(format, width, (wint_t)value);
        return true;
    }

    const char *source = text;
    size_t size = mbsrtowcs(NULL, &source, 0, &state);

    if (size == (size_t)-1)
        goto invalid_multibyte;

    wchar_t *value = NULL;

    if (size < SIZE_MAX / sizeof(*value))
        value = malloc((size + 1) * sizeof(*value));
    if (!value) {
        fputs("printf: could not allocate wide string\n", stderr);
        return false;
    }

    source = text;
    state = (mbstate_t){0};
    if (mbsrtowcs(value, &source, size + 1, &state) == (size_t)-1) {
        free(value);
        goto invalid_multibyte;
    }

    printf(format, width, precision, value);
    free(value);
    return true;

invalid_multibyte:
    fprintf(stderr, "printf: %s: invalid multibyte character\n", text);
    return false;
}

int main(int argc, char *argv[]) {
    if (atexit(close_stdout) != 0) {
        fputs("printf: could not register stdout cleanup\n", stderr);
        return EXIT_FAILURE;
    }

    if (argc < 2) {
        fputs("printf: missing operand\n", stderr);
        return EXIT_FAILURE;
    }

    const char *option = argc == 2 ? argv[1] : "";

    if (strcmp(option, "--help") == 0 || strcmp(option, "-h") == 0) {
        printf(help_message, argv[0], argv[0]);
        return EXIT_SUCCESS;
    }

    if (strcmp(option, "--version") == 0 || strcmp(option, "-v") == 0) {
        printf(version_message, MAJOR_VERSION, MINOR_VERSION);
        return EXIT_SUCCESS;
    }

    setlocale(LC_CTYPE, "");
    char **arg = argv + 2;

    do {
        const char *fmt = argv[1];
        char **previous_arg = arg;

        while (*fmt) {
            switch (*fmt++) {
            case '%': {
                if (*fmt == '%') {
                    putchar('%');
                    fmt++;
                    break;
                }

                const char *conversion = fmt;
                unsigned flags = parse_flags(&fmt);
                int width;
                int precision = -1;

                if (*fmt == '*') {
                    fmt++;

                    if (!parse_dynamic_number(&arg, &width))
                        return EXIT_FAILURE;

                    if (width < 0 && width != INT_MIN) {
                        flags |= FLAG_LEFT;
                        width = -width;
                    }
                }
                else {
                    width = parse_number(&fmt);
                }

                if (width < 0) {
                    fputs("printf: field width too large\n", stderr);
                    return EXIT_FAILURE;
                }

                if (*fmt == '.') {
                    fmt++;

                    if (*fmt == '*') {
                        fmt++;

                        if (!parse_dynamic_number(&arg, &precision))
                            return EXIT_FAILURE;
                        if (precision < 0)
                            precision = -1;
                    }
                    else {
                        precision = parse_number(&fmt);

                        if (precision < 0) {
                            fputs("printf: precision too large\n", stderr);
                            return EXIT_FAILURE;
                        }
                    }
                }

                length_t length = parse_length(&fmt);

                if (!*fmt) {
                    fputs("printf: incomplete conversion\n", stderr);
                    return EXIT_FAILURE;
                }

                char specifier = *fmt++;
                char format[16];
                char *p = format;

                *p++ = '%';

                if (flags & FLAG_LEFT)
                    *p++ = '-';
                if (flags & FLAG_PLUS)
                    *p++ = '+';
                if (flags & FLAG_SPACE)
                    *p++ = ' ';
                if (flags & FLAG_ZERO)
                    *p++ = '0';
                if (flags & FLAG_ALT)
                    *p++ = '#';

                *p++ = '*';

                if (specifier != 'c') {
                    *p++ = '.';
                    *p++ = '*';
                }

                switch (specifier) {
                case 'd':
                case 'i': {
                    if ((flags & FLAG_ALT) || length == LEN_CAP_L ||
                        length == LEN_Z)
                        goto invalid_format;

                    intmax_t value = 0;

                    if (*arg && !parse_signed(*arg++, &value))
                        return EXIT_FAILURE;

                    value = cast_signed(value, length);

                    *p++ = 'j';
                    *p++ = specifier;
                    *p = '\0';

                    printf(format, width, precision, value);
                    break;
                }

                case 'u':
                case 'o':
                case 'x':
                case 'X': {
                    if ((flags & (FLAG_PLUS | FLAG_SPACE)) ||
                        (specifier == 'u' && (flags & FLAG_ALT)) ||
                        length == LEN_CAP_L || length == LEN_T)
                        goto invalid_format;

                    uintmax_t value = 0;

                    if (*arg && !parse_unsigned(*arg++, &value))
                        return EXIT_FAILURE;

                    value = cast_unsigned(value, length);

                    *p++ = 'j';
                    *p++ = specifier;
                    *p = '\0';

                    printf(format, width, precision, value);
                    break;
                }

                case 'f':
                case 'F':
                case 'e':
                case 'E':
                case 'g':
                case 'G':
                case 'a':
                case 'A': {
                    if (length != LEN_NONE && length != LEN_L &&
                        length != LEN_CAP_L)
                        goto invalid_format;

                    long double value = 0.0L;

                    if (*arg && !parse_float(*arg++, &value))
                        return EXIT_FAILURE;

                    if (length == LEN_CAP_L)
                        *p++ = 'L';

                    *p++ = specifier;
                    *p = '\0';

                    if (length == LEN_CAP_L)
                        printf(format, width, precision, value);
                    else
                        printf(format, width, precision, (double)value);

                    break;
                }

                case 's':
                case 'c': {
                    if ((flags & ~FLAG_LEFT) ||
                        (length != LEN_NONE && length != LEN_L) ||
                        (specifier == 'c' && precision != -1))
                        goto invalid_format;

                    const char *value = *arg ? *arg++ : "";

                    if (length == LEN_L)
                        *p++ = 'l';
                    *p++ = specifier;
                    *p = '\0';

                    if (length == LEN_L) {
                        if (!print_wide(format, specifier, width, precision,
                                        value))
                            return EXIT_FAILURE;
                    }
                    else if (specifier == 's') {
                        printf(format, width, precision, value);
                    }
                    else {
                        printf(format, width, (unsigned char)*value);
                    }
                    break;
                }

                case 'b':
                case 'q': {
                    if (conversion != fmt - 1)
                        goto invalid_format;

                    const char *value = *arg ? *arg++ : "";

                    if (specifier == 'q') {
                        print_quoted(value);
                    }
                    else {
                        int result = print_escaped(value);

                        if (result == ESCAPE_STOP)
                            return EXIT_SUCCESS;
                        if (result == ESCAPE_ERROR)
                            return EXIT_FAILURE;
                    }
                    break;
                }

                default:
                invalid_format:
                    fprintf(stderr, "printf: invalid conversion: %%%c\n",
                            specifier);
                    return EXIT_FAILURE;
                }

                break;
            }

            case '\\': {
                const char *escape = fmt;
                int c = read_escape(&fmt, false);

                if (c == ESCAPE_STOP)
                    return EXIT_SUCCESS;
                if (c == ESCAPE_ERROR)
                    return EXIT_FAILURE;

                putchar(c);
                if (fmt == escape && *fmt)
                    putchar((unsigned char)*fmt++);
                break;
            }

            default:
                putchar(fmt[-1]);
                break;
            }
        }

        if (previous_arg == arg)
            break;

    } while (*arg);

    return EXIT_SUCCESS;
}
