#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../utils.h"

uint32_t distance(char *program) {
    int32_t positions[256] = {0};
    positions['r'] = 0;
    positions['o'] = 1;
    positions['y'] = 2;
    positions['g'] = 3;
    positions['b'] = 4;
    positions['v'] = 5;

    int32_t pos = 0;
    uint32_t dist = 0;

    while (*program && *program != '\n') {
        int32_t next = positions[*program];
        if (pos == next) {
            dist += 6;
        } else {
            dist += (next - pos + 6) % 6;
            pos = next;
        }
        program++;
    }

    return dist;
}

uint32_t part1(FILE *input) {
    char *line = NULL;
    size_t n = 0;
    if (getline(&line, &n, input) == -1) {
        perror("could not read line\n");
        return 0;
    }

    uint32_t dist = distance(line);

    free(line);
    return dist;
}

uint32_t part2(FILE *input) {
    char *line = NULL;
    size_t n = 0;
    if (getline(&line, &n, input) == -1) {
        perror("could not read line\n");
        return 0;
    }

    uint32_t counts[256] = {0};
    char *curr = line;
    while (*curr && *curr != '\n') {
        ++counts[*curr];
        ++curr;
    }

    char *program = malloc(strlen(line) + 1);
    curr = program;
    for (int c = 0; c < 6; ++c) {
        char color = "rvbgyo"[c];
        for (int i = 0; i < counts[color]; ++i) {
            *curr++ = color;
        }
    }

    uint32_t dist = distance(program);

    free(line);
    free(program);
    return dist;
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    printf("part 1: %d\n", part1(input));
    if (reset_input(input)) return 1;
    printf("part 2: %d\n", part2(input));

    return close_input(input);
}