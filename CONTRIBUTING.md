# Contributing

All of contributions are welcome!

## Getting Started

Fork the repository and create a new branch for your changes.

```sh
git switch -c feat/example
```

## How to Build

You'll need GNU Make and a C compiler such as GCC or Clang.
Run `make` from the repository root to build all utilities in `build/`.

To build and run a single utility, use its path as the target.

```sh
make build/yes
./build/yes hello | head -n 3
```

The Makefile automatically builds each `src/<name>.c` as `build/<name>`.
Use `make clean` to remove the build directory.

## Code Style

Just run clang-format

```sh
find src tests -type f \( -name '*.c' -o -name '*.h' \) -exec clang-format -i {} +
```

## Commit Messages

Use the provided commit message template.

```sh
git config --local commit.template .gitmessage
```

## Pull Requests

- Keep each pull request focused on a single change.
- Describe the purpose of your changes.

## License

By submitting a contribution, you agree to license your
contribution under the project's license.
