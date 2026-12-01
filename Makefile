DAYS = $(wildcard 0*/main.out) $(wildcard 1*/main.out)

.PHONY: all
all: $(DAYS)

%.out: %.c utils.c utils.h
	@clang -o $@ utils.c $<

