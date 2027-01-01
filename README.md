# boreutils

A collection of portable, self-contained Unix utilities written in C.
Pick what you need and compile it yourself.

## Build and test

You'll need GNU Make (`make` or `gmake`) and a C compiler. Running the tests
also requires GNU `timeout` and `head` from GNU coreutils. The tests recognize
both the plain names and the `gtimeout`/`ghead` names used on some systems.
On macOS, install `coreutils` with Homebrew.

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

CI is configured to run this suite on Ubuntu (glibc), Alpine (musl), macOS,
FreeBSD, OpenBSD, NetBSD, DragonFlyBSD, Oracle Solaris, OmniOS, and OpenIndiana.
AIX and HP-UX are not covered by the hosted jobs.

Each `src/<name>.c` is compiled into `build/<name>`.

If `tests/<name>/test.sh` exists, `make test` runs it with the absolute path to the executable.