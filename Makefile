CFLAGS ?= -O2

PROGRAMS := $(patsubst src/%.c,build/%,$(wildcard src/*.c))
TESTS := $(patsubst tests/%/test.sh,test-%,$(wildcard tests/*/test.sh))

.PHONY: all test $(TESTS) clean

all: $(PROGRAMS)

build/%: src/%.c Makefile | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

build:
	mkdir -p $@

test: all $(TESTS)

$(TESTS): test-%: build/%
	sh tests/$*/test.sh "$(abspath $<)"

clean:
	rm -rf build
