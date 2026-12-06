#include <stdbool.h>
#include <stdio.h>

extern FILE *open_input(int argc, char **argv);
extern int reset_input(FILE *input);
extern int close_input(FILE *input);

typedef struct ringbuf_t {
    size_t *values;
    size_t capacity;
    size_t head;
    size_t tail;
} ringbuf_t;

extern ringbuf_t *ringbuf_init(size_t capacity);
extern void ringbuf_free(ringbuf_t *ringbuf);
extern bool ringbuf_empty(ringbuf_t *ringbuf);
extern size_t ringbuf_len(ringbuf_t *ringbuf);
extern bool ringbuf_push_back(ringbuf_t *ringbuf, size_t value);
extern size_t ringbuf_pop_front(ringbuf_t *ringbuf);

