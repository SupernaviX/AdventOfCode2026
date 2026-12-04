#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../utils.h"

bool matches(char *barcode, char *instrs) {
    int instrlen = strlen(instrs);
    if (!instrlen) return false;
    for (int index = 0; barcode[index]; ++index) {
        char curr = barcode[index];
        if (curr != '?' && curr != instrs[index % instrlen]) return false;
    }
    return true;
}

uint32_t find_match_len(char *barcode) {
    int barcodelen = strlen(barcode);
    char *instrs = malloc(barcodelen);
    int len = 1;
    while (len < barcodelen) {
        for (int i = 0; i < len; ++i) {
            instrs[i] = '?';
            for (int b = i; b < barcodelen; b += len) {
                if (barcode[b] != '?') {
                    instrs[i] = barcode[b];
                    break;
                }
            }
        }
        instrs[len] = '\0';
        if (matches(barcode, instrs)) break;
        ++len;
    }
    free(instrs);
    return len;
}

uint32_t part1(FILE *input) {
    uint32_t total = 0;

    char *line = NULL;
    size_t n = 0;
    while (getline(&line, &n, input) != -1) {
        int barcodelen = strchr(line, '\n') - line;
        line[barcodelen] = '\0';
        total += find_match_len(line);
    }

    free(line);
    return total;
}

uint32_t part2(FILE *input) {
    int barcodelen = 0;
    int barcodecap = 8;
    char *barcode = malloc(barcodecap);

    char *line = NULL;
    size_t n = 0;
    while (getline(&line, &n, input) != -1) {
        int linelen = strchr(line, '\n') - line;
        if (barcodelen + linelen >= barcodecap) {
            barcodecap *= 2;
            barcode = realloc(barcode, barcodecap);
        }
        memcpy(barcode + barcodelen, line, linelen);
        barcodelen += linelen;
    }
    barcode[barcodelen] = '\0';
    free(line);

    uint32_t result = find_match_len(barcode);    
    free(barcode);
    return result;
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    printf("part 1: %d\n", part1(input));
    if (reset_input(input)) return 1;
    printf("part 2: %d\n", part2(input));

    return close_input(input);
}
