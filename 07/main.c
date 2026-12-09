#include "../utils.h"
#include <stdlib.h>
#include <string.h>
#include <z3.h>

typedef struct symbol_t {
    char *name;
    Z3_ast x;
    Z3_ast y;
} symbol_t;

typedef struct symtable_t {
    symbol_t *symbols;
    size_t len;
    size_t capacity;
    Z3_context context;
    char namebuf[256];
} symtable_t;

symtable_t *symtable_init(Z3_context context, size_t capacity) {
    symtable_t *symtable = malloc(sizeof(symtable_t));
    symtable->symbols = malloc(sizeof(symbol_t) * capacity);
    symtable->len = 0;
    symtable->capacity = capacity;
    symtable->context = context;
    memset(symtable->namebuf, 0, 256);
    return symtable;
}

void symtable_free(symtable_t *symtable) {
    for (int i = 0; i < symtable->len; ++i) {
        free(symtable->symbols[i].name);
    }
    free(symtable->symbols);
    free(symtable);
}

int symtable_find(symtable_t *symtable, char *symbol) {
    for (int i = 0; i < symtable->len; ++i) {
        if (!strcmp(symtable->symbols[i].name, symbol)) {
            return i;
        }
    }
    return -1;
}

size_t symtable_add(symtable_t *symtable, char *symbol) {
    int old = symtable_find(symtable, symbol);
    if (old > -1) {
        free(symbol);
        return old;
    }
    if (symtable->len == symtable->capacity) {
        symtable->capacity *= 2;
        symtable->symbols = realloc(symtable->symbols, sizeof(symbol_t) * symtable->capacity);
    }
    size_t id = symtable->len;
    symtable->symbols[id].name = symbol;

    Z3_sort ty = Z3_mk_real_sort(symtable->context);
    strcpy(symtable->namebuf, symbol);
    size_t namelen = strlen(symbol);
    symtable->namebuf[namelen] = '_';
    symtable->namebuf[namelen + 1] = 'x';
    symtable->namebuf[namelen + 2] = '\0';
    symtable->symbols[id].x = Z3_mk_const(symtable->context, Z3_mk_string_symbol(symtable->context, symtable->namebuf), ty);
    symtable->namebuf[namelen + 1] = 'y';
    symtable->symbols[id].y = Z3_mk_const(symtable->context, Z3_mk_string_symbol(symtable->context, symtable->namebuf), ty);

    ++symtable->len;
    return id;
}
#pragma endregion

typedef struct coords_t {
    int x;
    int y;
} coords_t;

typedef enum instruction_type_t {
    UNKNOWN,
    AT,
    FROM,
    BETWEEN,
} instruction_type_t;

typedef struct instruction_t {
    instruction_type_t type;
    size_t loc;
    struct {
        coords_t at;
        struct {
            coords_t delta;
            size_t start;
        } from;
        struct {
            size_t first;
            size_t second;
        } between;
    } data;
} instruction_t;

typedef struct world_t {
    symtable_t *symbols;
    instruction_t *instrs;
    size_t len;
    size_t capacity;
} world_t;

world_t *world_init(Z3_context context, size_t capacity) {
    world_t *world = malloc(sizeof(world_t));
    world->symbols = symtable_init(context, capacity);
    world->instrs = malloc(sizeof(instruction_t) * capacity);
    world->len = 0;
    world->capacity = capacity;
    return world;
}

void world_free(world_t *world) {
    symtable_free(world->symbols);
    free(world->instrs);
    free(world);
}

// returns remainder of line after parsing the ident
char *parse_ident(char *line, char **ident) {
    char *identend = strchr(line, ' ');
    if (!identend) identend = strchr(line, '\n');
    if (!identend) identend = strchr(line, '\0');
    int identlen = identend - line;
    char *id = malloc(identlen + 1);
    memcpy(id, line, identlen);
    id[identlen] = '\0';
    *ident = id;
    return identend;
}

// returns remainder of line after parsing the coords
char *parse_coords(char *line, coords_t *coords) {
    char *rest = line;
    char *comma;

    int x = strtol(rest, &comma, 10);
    if (rest == comma) return line;
    if (*comma != ',') return line;

    int y = strtol(comma + 1, &rest, 10);
    if (comma + 1 == rest) return line;
    coords->x = x;
    coords->y = y;
    return rest;
}

Z3_ast mk_real(Z3_context ctx, int value) {
    return Z3_mk_real(ctx, value, 1);
}
Z3_ast mk_add(Z3_context ctx, Z3_ast first, Z3_ast second) {
    Z3_ast args[2] = {first, second};
    return Z3_mk_add(ctx, 2, args);
}
Z3_ast mk_sub(Z3_context ctx, Z3_ast first, Z3_ast second) {
    Z3_ast args[2] = {first, second};
    return Z3_mk_sub(ctx, 2, args);
}

coords_t solve(FILE *input, char *solve_for) {
    coords_t result = {0};

    Z3_config config = Z3_mk_config();
    Z3_set_param_value(config, "model", "true");
    Z3_set_param_value(config, "proof", "true");
    Z3_context ctx = Z3_mk_context(config);
    Z3_solver solver = Z3_mk_solver(ctx);

    world_t *world = world_init(ctx, 8);

    char *line = NULL;
    size_t n = 0;

    while (getline(&line, &n, input) != -1) {
        char *ident;
        char *rest = parse_ident(line, &ident);
        size_t id = symtable_add(world->symbols, ident);

        if (world->len == world->capacity) {
            world->capacity *= 2;
            world->instrs = realloc(world->instrs, sizeof(instruction_t) * world->capacity);
        }
        instruction_t *instr = &world->instrs[world->len++];
        rest += 4; // strlen(" is ")
        instr->loc = id;
        if (!strncmp(rest, "at ", 3)) {
            rest += 3;
            instr->type = AT;
            rest = parse_coords(rest, &instr->data.at);
        } else if (!strncmp(rest, "between ", 8)) {
            rest += 8;
            instr->type = BETWEEN;
            char *first;
            char *second;
            rest = parse_ident(rest, &first);
            instr->data.between.first = symtable_add(world->symbols, first);
            rest += 5; // strlen(" and ")
            rest = parse_ident(rest, &second);
            instr->data.between.second = symtable_add(world->symbols, second);
        } else {
            instr->type = FROM;
            rest = parse_coords(rest, &instr->data.from.delta);
            rest += 6; // strlen(" from ")
            char *from;
            rest = parse_ident(rest, &from);
            instr->data.from.start = symtable_add(world->symbols, from);
        }
    }
    free(line);

    for (int i = 0; i < world->len; ++i) {
        instruction_t *instr = &world->instrs[i];
        symbol_t *loc = &world->symbols->symbols[instr->loc];
        symbol_t *start;
        symbol_t *first;
        symbol_t *second;

        switch (instr->type) {
            default: break;
            case AT:
                Z3_solver_assert(ctx, solver, Z3_mk_eq(ctx, loc->x, mk_real(ctx, instr->data.at.x)));
                Z3_solver_assert(ctx, solver, Z3_mk_eq(ctx, loc->y, mk_real(ctx, instr->data.at.y)));
                break;
            case FROM:
                start = &world->symbols->symbols[instr->data.from.start];
                Z3_solver_assert(ctx, solver, Z3_mk_eq(ctx,
                    mk_sub(ctx,
                        loc->x,
                        mk_real(ctx, instr->data.from.delta.x)),
                    start->x));
                Z3_solver_assert(ctx, solver, Z3_mk_eq(ctx,
                    mk_sub(ctx,
                        loc->y,
                        mk_real(ctx, instr->data.from.delta.y)),
                    start->y));
                break;
            case BETWEEN:
                first = &world->symbols->symbols[instr->data.between.first];
                second = &world->symbols->symbols[instr->data.between.second];
                Z3_solver_assert(ctx, solver, Z3_mk_eq(ctx,
                    mk_add(ctx, loc->x, loc->x),
                    mk_add(ctx, first->x, second->x)
                ));
                Z3_solver_assert(ctx, solver, Z3_mk_eq(ctx,
                    mk_add(ctx, loc->y, loc->y),
                    mk_add(ctx, first->y, second->y)
                ));
                break;
        }
    }

    Z3_lbool sat = Z3_solver_check(ctx, solver);
    if (sat != Z3_L_TRUE) {
        fprintf(stderr, "unsatisfiable\n");
        Z3_ast proof = Z3_solver_get_proof(ctx, solver);
        fprintf(stderr, "%s\n", Z3_ast_to_string(ctx, proof));
        return result;
    }
    Z3_model model = Z3_solver_get_model(ctx, solver);
    int x_id = symtable_find(world->symbols, solve_for);
    if (x_id == -1) return result;
    symbol_t *x_sym = &world->symbols->symbols[x_id];

    Z3_ast x_ast;
    Z3_ast y_ast;
    if (!Z3_model_eval(ctx, model, x_sym->x, true, &x_ast) ||
        !Z3_model_eval(ctx, model, x_sym->y, true, &y_ast)) {
        fprintf(stderr, "could not resolve\n");
    }
    Z3_get_numeral_int(ctx, x_ast, &result.x);
    Z3_get_numeral_int(ctx, y_ast, &result.y);

    world_free(world);
    Z3_del_context(ctx);
    Z3_del_config(config);
    return result;
}

coords_t part1(FILE *input) {
    return solve(input, "SHOVEL");
}

coords_t part2(FILE *input) {
    return solve(input, "X");
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    coords_t result;
    result = part1(input);
    printf("part 1: %d,%d\n", result.x, result.y);
    if (reset_input(input)) return 1;
    result = part2(input);
    printf("part 2: %d,%d\n", result.x, result.y);

    return close_input(input);
}
