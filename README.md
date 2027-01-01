# boreutils

Portable utilities born out of boredom. or maybe c portfolio...?

## Build and test

Use GNU Make and a C compiler. The tests also need GNU `timeout`.
On macOS, install `coreutils` with Homebrew and add
`$(brew --prefix coreutils)/libexec/gnubin` to your `PATH`.

```sh
make             # Build all utilities in build/
make build/yes   # Build only yes
make test        # Build all utilities and run the tests
make test/yes    # Run only the tests for yes
make clean       # Remove build/
```

When changing compilers or flags, force a rebuild with `-B`, for example
`make -B test CC=clang`.

Each `src/<name>.c` builds as `build/<name>`. If `tests/<name>/test.sh`
exists, `make test` passes it the absolute path to the executable.
