#include "../utils.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef enum opcode_t {
    OPCODE_PLUS,
    OPCODE_MINUS,
} opcode_t;

typedef enum cond_t {
    COND_NONE,
    COND_LT,
    COND_GT,
} cond_t;

typedef struct op_t {
    opcode_t code;
    int64_t imm;
    cond_t cond;
    int64_t cond_imm;
} op_t;

typedef struct program_t {
    op_t *code;
    size_t code_len;
} program_t;

program_t *program_parse(FILE *input) {
    char *line = NULL;
    size_t n = 0;

    size_t capacity = 8;
    op_t *code = malloc(sizeof(op_t) * capacity);
    size_t code_len = 0;
    while(getline(&line, &n, input) != -1) {
        if (strncmp(line, "acc = ", 6)) break;
        if (code_len == capacity) {
            capacity *= 2;
            code = realloc(code, sizeof(op_t) * capacity);
        }
        op_t *op = &code[code_len++];
        
        char *rest = line + 6;
        char *next;
        if (!strncmp(rest, "acc + ", 6)) {
            op->code = OPCODE_PLUS;
            rest += 6;
            op->imm = strtol(rest, &next, 10);
            if (rest == next) goto cleanup;
            rest = next;
        } else {
            op->code = OPCODE_MINUS;
            op->imm = strtol(rest, &next, 10);
            if (rest == next) goto cleanup;
            rest = next;
            if (strncmp(rest, " - acc", 6)) goto cleanup;
            rest += 6;
        }
        if (strncmp(rest, " if acc ", 8)) {
            op->cond = COND_NONE;
            continue;
        }
        rest += 8;
        if (!strncmp(rest, "< ", 2)) {
            op->cond = COND_LT;
            rest += 2;
        } else if (!strncmp(rest, "> ", 2)) {
            op->cond = COND_GT;
            rest += 2;
        } else {
            goto cleanup;
        }
        op->cond_imm = strtol(rest, &next, 10);
        if (rest == next) goto cleanup;
    }
    free(line);
    program_t *program = malloc(sizeof(program_t));
    program->code = code;
    program->code_len = code_len;
    return program;

cleanup:
    free(line);
    free(code);
    return NULL;
}

void program_free(program_t *program) {
    free(program->code);
    free(program);
}

int64_t program_execute(program_t *program, int64_t acc) {
    for (size_t ip = 0; ip < program->code_len; ++ip) {
        op_t *op = &program->code[ip];
        if (op->cond == COND_LT && acc >= op->cond_imm) continue;
        if (op->cond == COND_GT && acc <= op->cond_imm) continue;
        if (op->code == OPCODE_PLUS) {
            acc += op->imm;
        }
        if (op->code == OPCODE_MINUS) {
            acc = op->imm - acc;
        }
    }
    return acc;
}

int64_t part1(FILE *input) {
    program_t *program = program_parse(input);
    if (!program) return 0;
    int64_t result = program_execute(program, 2026);
    program_free(program);
    return result;
}

typedef struct rangeset_t {
    int64_t start;
    int64_t end;
    struct rangeset_t *next;
} rangeset_t;

rangeset_t *rangeset_init(int64_t start, int64_t end) {
    rangeset_t *rangeset = malloc(sizeof(rangeset_t));
    rangeset->start = start;
    rangeset->end = end;
    rangeset->next = NULL;
    return rangeset;
}

void rangeset_free(rangeset_t *rangeset) {
    while (rangeset) {
        rangeset_t *next = rangeset->next;
        free(rangeset);
        rangeset = next;
    }
}

void rangeset_display(rangeset_t *rangeset) {
    while (rangeset) {
        if (rangeset->start == rangeset->end) {
            printf("%zd", rangeset->start);
        } else {
            printf("[%zd-%zd]", rangeset->start, rangeset->end);
        }
        rangeset = rangeset->next;
        if (rangeset) printf(", ");
    }
    printf("\n");
}

rangeset_t *rangeset_clone(rangeset_t *rangeset) {
    if (!rangeset) return NULL;
    rangeset_t *new_rangeset = malloc(sizeof(rangeset_t));
    new_rangeset->start = rangeset->start;
    new_rangeset->end = rangeset->end;
    new_rangeset->next = rangeset_clone(rangeset->next);
    return new_rangeset;
}

uint64_t rangeset_count(rangeset_t *rangeset) {
    uint64_t result = 0;
    while (rangeset) {
        result += (rangeset->end - rangeset->start) + 1;
        rangeset = rangeset->next;
    }
    return result;
}

rangeset_t *rangeset_filter(rangeset_t *range, int64_t min, int64_t max) {
    if (!range) return NULL;
    if (range->start > max) {
        rangeset_free(range);
        return NULL;
    }
    if (range->end < min) {
        free(range);
        return rangeset_filter(range->next, min, max);
    }
    if (range->start < min) range->start = min;
    if (range->end > max) range->end = max;
    range->next = rangeset_filter(range->next, min, max);
    return range;
}

rangeset_t *rangeset_merge(rangeset_t *lhs, rangeset_t *rhs) {
    if (!lhs) return rhs;
    if (!rhs) return lhs;

    rangeset_t *head = NULL;
    rangeset_t *tail = NULL;
    while (lhs && rhs) {
        rangeset_t *next = NULL;

        if (lhs->end < rhs->start) {
            // disjoint (place lhs first)
            next = lhs;
            lhs = lhs->next;
        } else if (rhs->end < lhs->start) {
            // disjoint (place rhs first)
            next = rhs;
            rhs = rhs->next;
        } else {
            // overlapping
            if (lhs->end < rhs->end) {
                next = lhs;
                lhs = lhs->next;
            } else {
                next = rhs;
                rhs = rhs->next;
            }
            if (lhs && next->start > lhs->start) next->start = lhs->start;
            if (rhs && next->start > rhs->start) next->start = rhs->start;
            while (lhs && next->end >= lhs->end) {
                rangeset_t *tmp = lhs;
                lhs = lhs->next;
                free(tmp);
            }
            while (rhs && next->end >= rhs->end) {
                rangeset_t *tmp = rhs;
                rhs = rhs->next;
                free(tmp);
            }
        }
        next->next = NULL;
        if (!tail) {
            head = next;
        } else {
            tail->next = next;
        }
        tail = next;
    }
    if (lhs) tail->next = lhs;
    if (rhs) tail->next = rhs;

    // prune overlapping/duplicate ranges
    tail = head;
    while (tail && tail->next) {
        rangeset_t *next = tail->next;
        if (tail->end + 1 >= next->start) {
            if (tail->end < next->end) tail->end = next->end;
            tail->next = next->next;
            free(next);
        } else {
            tail = next;
        }
    }
    return head;
}

rangeset_t *rangeset_invert_plus(rangeset_t *outputs, int64_t addend) {
    rangeset_t *next = outputs;
    while (next != NULL) {
        next->start -= addend;
        next->end -= addend;
        next = next->next;
    }
    return outputs;
}

rangeset_t *rangeset_invert_minus(rangeset_t *outputs, int64_t minuend) {
    rangeset_t *next = outputs;
    rangeset_t *result = NULL;
    while (next != NULL) {
        rangeset_t *n2 = next->next;
        next->next = result;
        result = next;
        int64_t new_start = minuend - next->end;
        int64_t new_end = minuend - next->start;
        next->start = new_start;
        next->end = new_end;
        next = n2;
    }
    return result;
}

rangeset_t *rangeset_invert(rangeset_t *outputs, opcode_t code, int64_t imm) {
    if (code == OPCODE_PLUS) {
        return rangeset_invert_plus(outputs, imm);
    }
    if (code == OPCODE_MINUS) {
        return rangeset_invert_minus(outputs, imm);
    }
    return outputs;
}

rangeset_t *program_invert(program_t *program, int64_t target) {
    rangeset_t *acc = rangeset_init(target, target);

    size_t ip = program->code_len;
    while (ip > 0) {
        --ip;
        op_t *op = &program->code[ip];
        if (op->cond == COND_NONE) {
            acc = rangeset_invert(acc, op->code, op->imm);
        } else {
            int64_t unchanged_min = INT64_MIN;
            int64_t unchanged_max = INT64_MAX;
            int64_t changed_min = INT64_MIN;
            int64_t changed_max = INT64_MAX;
            if (op->cond == COND_GT)  {
                unchanged_max = op->cond_imm;
                changed_min = op->cond_imm + 1;
            }
            if (op->cond == COND_LT) {
                unchanged_min = op->cond_imm;
                changed_max = op->cond_imm - 1;
            }
            rangeset_t *unchanged = rangeset_filter(rangeset_clone(acc), unchanged_min, unchanged_max);
            rangeset_t *changed = rangeset_filter(rangeset_invert(acc, op->code, op->imm), changed_min, changed_max);
            acc = rangeset_merge(unchanged, changed);
        }
    }

    return acc;
}

uint64_t part2(FILE *input) {
    program_t *program = program_parse(input);
    if (!program) return 0;
    rangeset_t *inputs = program_invert(program, 2026);
    uint64_t result = rangeset_count(inputs);
    rangeset_free(inputs);
    program_free(program);
    return result;
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    printf("part 1: %ld\n", part1(input));
    if (reset_input(input)) return 1;
    printf("part 2: %lu\n", part2(input));

    return close_input(input);
}
