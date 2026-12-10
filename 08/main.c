#include "../utils.h"
#include <stdlib.h>
#include <string.h>

typedef struct world_t {
    char *buffer;
    size_t step;
    size_t length;
    size_t target_start;
    size_t target_length;
} world_t;

world_t *world_parse(FILE *input) {
    world_t *world = malloc(sizeof(world_t));
    world->step = 0;

    char *line = NULL;
    size_t n = 0;

    if (getline(&line, &n, input) == -1 || strncmp(line, "Seed: ", 6)) {
        goto cleanup;
    }
    world->length = strchr(line, '\n') - (line + 6);
    world->buffer = malloc(world->length + 1);
    memcpy(world->buffer, line + 6, world->length);
    world->buffer[world->length] = '\0';

    if (getline(&line, &n, input) == -1 || strncmp(line, "Password start: ", 16)) {
        goto cleanup_buffer;
    }
    char *rest;
    world->target_start = strtol(line + 16, &rest, 10) - 1;
    if (rest == line + 16) {
        goto cleanup_buffer;
    }

    if (getline(&line, &n, input) == -1 || strncmp(line, "Password length: ", 17)) {
        goto cleanup_buffer;
    }
    world->target_length = strtol(line + 16, &rest, 10);
    if (rest == line + 16) {
        goto cleanup_buffer;
    }
    free(line);
    return world;

cleanup_buffer:
    free(world->buffer);
cleanup:
    free(world);
    if (line) free(line);
    fprintf(stderr, "could not parse input\n");
    return NULL;
}

void world_free(world_t *world) {
    free(world->buffer);
    free(world);
}

char world_nth_char(world_t *world, size_t n) {
    if (n < world->length) return world->buffer[n];
    size_t pos = world->length;
    size_t step = 1;
    while(pos < n) {
        pos += step++;
    }
    if (pos == n) {
        pos = step - 1;
    } else {
        --step;
        pos -= n + 1;
    }
    //printf("%zu is %zu before the end of step %zu\n", n, pos, step);
    //printf("%zu source is %zu\n", n, (step - 1) + pos);
    return world_nth_char(world, (step - 1) + pos);
}

char *world_solve(world_t *world) {
    char *result = malloc(world->target_length + 1);
    result[world->target_length] = '\0';
    for (size_t i = 0; i < world->target_length; ++i) {
        result[i] = world_nth_char(world, world->target_start + i);
    }
    return result;
}

char *part1(FILE *input) {
    world_t *world = world_parse(input);
    char *result = world_solve(world);
    world_free(world);
    return result;
}

char *part2(FILE *input) {
    world_t *world = world_parse(input);
    world->target_start += 100000000000000;
    char *result = world_solve(world);
    world_free(world);
    return result;
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    char *result;
    result = part1(input);
    printf("part 1: %s\n", result);
    free(result);
    if (reset_input(input)) return 1;
    result = part2(input);
    printf("part 2: %s\n", result);
    free(result);

    return close_input(input);
}
