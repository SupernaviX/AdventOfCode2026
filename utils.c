#include "utils.h"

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
