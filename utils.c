#include "utils.h"
#include <stdlib.h>

FILE *open_input(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "missing input file\n");
        return NULL;
    }
    FILE *input = fopen(argv[1], "r");
    if (input == NULL) {
        perror("fopen failed");
    }
    return input;
}

int reset_input(FILE *input) {
    int result = fseek(input, 0, SEEK_SET);
    if (result) {
        perror("fseek failed");
    }
    return result;
}

int close_input(FILE *input) {
    int result = fclose(input);
    if (result) {
        perror("fclose failed");
    }
    return result;
}

ringbuf_t *ringbuf_init(size_t capacity) {
    ringbuf_t *ringbuf = malloc(sizeof(ringbuf_t));
    ringbuf->values = malloc(sizeof(size_t) * capacity);
    ringbuf->capacity = capacity;
    ringbuf->head = 0;
    ringbuf->tail = 0;
    return ringbuf;
}

void ringbuf_free(ringbuf_t *ringbuf) {
    free(ringbuf->values);
    free(ringbuf);
}

bool ringbuf_empty(ringbuf_t *ringbuf) {
    return ringbuf->head == ringbuf->tail;
}

size_t ringbuf_len(ringbuf_t *ringbuf) {
    return (ringbuf->tail + ringbuf->capacity - ringbuf->head) % ringbuf->capacity;
}

bool ringbuf_push_back(ringbuf_t *ringbuf, size_t value) {
    if ((ringbuf->tail + 1) % ringbuf->capacity == ringbuf->head) {
        return false;
    }
    ringbuf->values[ringbuf->tail++] = value;
    return true;
}

size_t ringbuf_pop_front(ringbuf_t *ringbuf) {
    return ringbuf->values[ringbuf->head++];
}

dringbuf_t *dringbuf_init(size_t capacity) {
    dringbuf_t *ringbuf = malloc(sizeof(dringbuf_t));
    ringbuf->values = malloc(sizeof(__uint128_t) * capacity);
    ringbuf->capacity = capacity;
    ringbuf->head = 0;
    ringbuf->tail = 0;
    return ringbuf;
}

void dringbuf_free(dringbuf_t *ringbuf) {
    free(ringbuf->values);
    free(ringbuf);
}

bool dringbuf_empty(dringbuf_t *ringbuf) {
    return ringbuf->head == ringbuf->tail;
}

size_t dringbuf_len(dringbuf_t *ringbuf) {
    return (ringbuf->tail + ringbuf->capacity - ringbuf->head) % ringbuf->capacity;
}

bool dringbuf_push_back(dringbuf_t *ringbuf, __uint128_t value) {
    if ((ringbuf->tail + 1) % ringbuf->capacity == ringbuf->head) {
        return false;
    }
    ringbuf->values[ringbuf->tail++] = value;
    return true;
}

__uint128_t dringbuf_pop_front(dringbuf_t *ringbuf) {
    return ringbuf->values[ringbuf->head++];
}
