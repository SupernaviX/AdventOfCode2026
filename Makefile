SRCFILES = $(wildcard 0*/*.c) $(wildcard 1*/*.c)
DSTFILES = $(SRCFILES:.c=.out)

.PHONY: all
all: $(DSTFILES)

%.out: %.c utils.c utils.h
	@clang -o $@ utils.c -lm $<

