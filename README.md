# boreutils

A collection of portable, self-contained Unix utilities written in C.
Pick what you need and compile it yourself.

## Build and test

You'll need GNU Make and a C compiler. Running tests also requires GNU `timeout`.

On macOS, install `coreutils` with Homebrew and add
`$(brew --prefix coreutils)/libexec/gnubin` to your `PATH`.

```sh
make             # Build everything
make build/yes   # Build only yes
make test        # Build and run all tests
make test/yes    # Test only yes
make clean       # Remove build/
```

Use `-B` to force a rebuild when changing compilers or flags.

```sh
make -B test CC=clang
```

To rebuild and run the full suite in C99, C11, C17, and C23 modes with strict
warnings, use a compiler that supports `-std=c23`:

```sh
make test-standards CC=gcc
make test-standards CC=clang
```

Each `src/<name>.c` is compiled into `build/<name>`.

If `tests/<name>/test.sh` exists, `make test` runs it with the absolute path to the executable.