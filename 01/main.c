#include <stdint.h>
#include <stdlib.h>
#include "../utils.h"

uint32_t part1(FILE *input) {
    #define INPUT_MAX 1000
    uint32_t counts[INPUT_MAX] = {0};
    char *line = NULL;
    size_t n = 0;
    while (getline(&line, &n, input) != -1) {
        char *end = NULL;
        uint32_t value = strtol(line, &end, 10);
        if (line == end) { printf("could not parse int\n"); return 0; }
        counts[value] += 1;
    }
    uint32_t highest[3] = {0};
    for (int i = 1; i < INPUT_MAX; ++i) {
        if (counts[i] > counts[highest[0]]) {
            highest[2] = highest[1];
            highest[1] = highest[0];
            highest[0] = i;
        } else if (counts[i] > counts[highest[1]]) {
            highest[2] = highest[1];
            highest[1] = i;
        } else if (counts[i] > counts[highest[2]]) {
            highest[2] = i;
        }
    }
    return highest[0] * highest[1] * highest[2];
}

uint32_t part2(FILE *input) {
    #define INPUT_MAX 1000
    int32_t counts[INPUT_MAX];
    for (int i = 0; i < INPUT_MAX; ++i) {
        counts[i] = -1;
    }
    char *line = NULL;
    size_t n = 0;
    while (getline(&line, &n, input) != -1) {
        char *end = NULL;
        uint32_t value = strtol(line, &end, 10);
        if (line == end) { printf("could not parse int\n"); return 0; }
        counts[value] += 1;
    }
    uint32_t lowest[3] = {0};
    for (int i = 1; i < INPUT_MAX; ++i) {
        if (counts[i] == -1) continue;
        if (counts[lowest[0]] < 0 || counts[i] < counts[lowest[0]]) {
            lowest[2] = lowest[1];
            lowest[1] = lowest[0];
            lowest[0] = i;
        } else if (counts[lowest[1]] < 0 || counts[i] < counts[lowest[1]]) {
            lowest[2] = lowest[1];
            lowest[1] = i;
        } else if (counts[lowest[2]] < 0 || counts[i] < counts[lowest[2]]) {
            lowest[2] = i;
        }
    }
    return lowest[0] * lowest[1] * lowest[2];
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    printf("part 1: %d\n", part1(input));
    if (reset_input(input)) return 1;
    printf("part 2: %d\n", part2(input));

    return close_input(input);
}
