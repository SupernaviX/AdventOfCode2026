SRCFILES = $(wildcard 0*/*.c) $(wildcard 1*/*.c)
DSTFILES = $(SRCFILES:.c=.out)

.PHONY: all
all: $(DSTFILES)

%.out: %.c utils.c utils.h
	@clang -o $@ utils.c -g -O3 -I ~/z3/include -L ~/z3/bin -lz3 -lm $<

