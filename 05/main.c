#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../utils.h"

typedef enum button_type_t {
    APPEND,
    MULTIPLY,
    DIVIDE,
    REPLACE,
    OCTAL,
    BACKSPACE,
} button_type_t;

typedef struct button_t {
    button_type_t type;
    uint8_t val;
    uint8_t val2;
} button_t;

button_t *parse_buttons(char *input, size_t *len) {
    size_t capacity = 8;
    size_t length = 0;
    button_t *buttons = malloc(sizeof(button_t) * capacity);
    while (*input == '[') {
        if (length >= capacity) {
            capacity *= 2;
            buttons = realloc(buttons, sizeof(button_t) * capacity);
        }

        ++input;
        if (!strncmp(input, "oct", 3)) {
            buttons[length].type = OCTAL;
            input += 3;
        } else if (!strncmp(input, "bksp", 4)) {
            buttons[length].type = BACKSPACE;
            input += 4;
        } else {
            if (*input == '*') {
                buttons[length].type = MULTIPLY;
                ++input;
            } else if (*input == '/') {
                buttons[length].type = DIVIDE;
                ++input;
            } else {
                buttons[length].type = APPEND;
            }
            buttons[length].val = *input - '0';
            ++input;
            if (!strncmp(input, "->", 2)) {
                buttons[length].type = REPLACE;
                input += 2;
                buttons[length].val2 = *input - '0';
                ++input;
            }
        }
        ++input;

        ++length;
        while (*input == ' ') ++input;
    }
    if (len) *len = length;
    return buttons;
}

uint32_t press_button(uint32_t value, button_t button) {
    uint32_t result;
    uint32_t digits;
    uint32_t old_value = value;
    switch (button.type) {
        default:
            fprintf(stderr, "weird input %d\n", button.type);
            return 0;
        case APPEND:
            result = value * 10 + button.val;
            return result > 9999 ? old_value : result;
        case MULTIPLY:
            result = value * button.val;
            return result > 9999 ? old_value : result;        
        case DIVIDE:
            return value / button.val;
        case REPLACE:
            result = 0;
            digits = 0;
            do {
                uint8_t digit = value % 10;
                result += (digit == button.val ? button.val2 : digit) * powf(10, digits);
                value /= 10;
                ++digits;
            } while (value > 0);
            return result;
        case OCTAL:
            result = 0;
            digits = 0;
            do {
                uint8_t digit = value % 8;
                result += (digit == button.val ? button.val2 : digit) * powf(10, digits);
                value /= 8;
                ++digits;
            } while (value > 0);
            return result > 9999 ? old_value : result;
        case BACKSPACE:
            return value / 10;
    }
}

uint32_t part1(FILE *input) {
    #define MAX_VALUES 10000

    char *line = NULL;
    size_t n = 0;
    if (getline(&line, &n, input) == -1) {
        perror("could not read line");
        return 0;
    }
    size_t buttonslen;
    button_t *buttons = parse_buttons(line, &buttonslen);

    bool values[MAX_VALUES] = {0};
    values[0] = true;

    for (int first = 0; first < buttonslen; ++first) {
        uint32_t firstres = press_button(0, buttons[first]);
        values[firstres] = true;
        for (int second = 0; second < buttonslen; ++second) {
            uint32_t secondres = press_button(firstres, buttons[second]);
            values[secondres] = true;
            for (int third = 0; third < buttonslen; ++third) {
                values[press_button(secondres, buttons[third])] = true;
            }
        }
    }

    uint32_t result = 0;
    for (int i = 0; i < MAX_VALUES; ++i) {
        if (values[i]) result += i;
    }

    free(buttons);
    return result;
}

uint32_t part2(FILE *input) {
    #define MAX_VALUES 10000

    char *line = NULL;
    size_t n = 0;
    if (getline(&line, &n, input) == -1) {
        perror("could not read line");
        return 0;
    }
    size_t buttonslen;
    button_t *buttons = parse_buttons(line, &buttonslen);

    bool values[MAX_VALUES] = {0};
    values[0] = true;

    uint32_t frontier[MAX_VALUES] = {0};
    frontier[0] = 0;
    size_t frontierlen = 1;

    while (frontierlen) {
        uint32_t start = frontier[frontierlen - 1];
        --frontierlen;
        for (int i = 0; i < buttonslen; ++i) {
            uint32_t next = press_button(start, buttons[i]);
            if (!values[next]) {
                values[next] = true;
                frontier[frontierlen++] = next;
            }
        }
    }

    uint32_t result = 0;
    for (int i = 0; i < MAX_VALUES; ++i) {
        if (values[i]) result += i;
    }

    free(buttons);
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
