CFLAGS ?= -O2

PROGRAMS := $(patsubst src/%.c,build/%,$(wildcard src/*.c))
TESTS := $(patsubst tests/%/test.sh,test/%,$(wildcard tests/*/test.sh))
TEST_ALIASES := $(patsubst test/%,test-%,$(TESTS))

.PHONY: all test test-standards $(TESTS) $(TEST_ALIASES) clean

all: $(PROGRAMS)

build/%: src/%.c Makefile | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

build:
	mkdir -p $@

test: all $(TESTS)

test-standards:
	+@set -e; for standard in c99 c11 c17 c23; do \
		printf '\n==> %s: %s\n' "$(CC)" "$$standard"; \
		$(MAKE) -B test CFLAGS="$(CFLAGS) -std=$$standard -Wall -Wextra -Wpedantic -Werror"; \
	done

$(TEST_ALIASES): test-%: test/%

$(TESTS): test/%: build/%
	sh tests/$*/test.sh "$(abspath $<)"

clean:
	rm -rf build
