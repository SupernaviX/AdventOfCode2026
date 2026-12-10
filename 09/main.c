#include "../utils.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef enum msotristateenum_t {
    NO = -1,
    MAYBE,
    YES,
} msotristateenum_t;

typedef enum dir_t {
    UP,
    DOWN,
    LEFT,
    RIGHT,
} dir_t;

#define DIRS 4

int dir_dx(dir_t dir) {
    switch (dir) {
        default: return 0;
        case LEFT: return -1;
        case RIGHT: return 1;
    }
}

int dir_dy(dir_t dir) {
    switch (dir) {
        default: return 0;
        case UP: return -1;
        case DOWN: return 1;
    }
}

dir_t dir_flip(dir_t dir) {
    switch (dir) {
        default: return dir;
        case UP: return DOWN;
        case DOWN: return UP;
        case LEFT: return RIGHT;
        case RIGHT: return LEFT;
    }
}

typedef struct cell_t {
    msotristateenum_t conns[DIRS];
} cell_t;

static cell_t CELL_BLOCK = {.conns = {NO, NO, NO, NO}};

int cell_conn_count(cell_t *cell) {
    int count = 0;
    if (cell->conns[UP] == YES) ++count;
    if (cell->conns[DOWN] == YES) ++count;
    if (cell->conns[LEFT] == YES) ++count;
    if (cell->conns[RIGHT] == YES) ++count;
    return count;
}

cell_t cell_parse(char raw) {
    switch (raw) {
        default: return (cell_t) { .conns = {MAYBE, MAYBE, MAYBE, MAYBE}};
        case '#': return CELL_BLOCK;
        case '|': return (cell_t) { .conns = {YES, YES, NO, NO}};
        case '-': return (cell_t) { .conns = {NO, NO, YES, YES}};
        case 'F': return (cell_t) { .conns = {NO, YES, NO, YES}};
        case '7': return (cell_t) { .conns = {NO, YES, YES, NO}};
        case 'L': return (cell_t) { .conns = {YES, NO, NO, YES}};
        case 'J': return (cell_t) { .conns = {YES, NO, YES, NO}};
    }
}

char cell_print(cell_t *cell) {
    msotristateenum_t up = cell->conns[UP];
    msotristateenum_t down = cell->conns[DOWN];
    msotristateenum_t left = cell->conns[LEFT];
    msotristateenum_t right = cell->conns[RIGHT];
    if (up == NO && down == NO && left == NO && right == NO) return '#';
    if (up == YES && down == YES) return '|';
    if (left == YES && right == YES) return '-';
    if (down == YES && right == YES) return 'F';
    if (down == YES && left == YES) return '7';
    if (up == YES && right == YES) return 'L';
    if (up == YES && left == YES) return 'J';
    if (up == YES) return '^';
    if (down == YES) return 'v';
    if (left == YES) return '<';
    if (right == YES) return '>';
    return '.';
}

bool cell_is_needed(cell_t *cell) {
    return cell->conns[0] != NO || cell->conns[1] != NO || cell->conns[2] != NO || cell->conns[3] != NO;
}

typedef struct grid_t {
    cell_t *cells;
    size_t side;
    size_t needed;
} grid_t;

grid_t *grid_parse(FILE *input) {
    char *line = NULL;
    size_t n = 0;

    if (getline(&line, &n, input) == -1) {
        fprintf(stderr, "could not read input\n");
        return NULL;
    }

    size_t side = strchr(line, '\n') - line;
    if (!side) {
        fprintf(stderr, "could not read input\n");
        free(line);
        return NULL;
    }

    cell_t *cells = calloc(side * side, sizeof(cell_t));
    size_t needed = 0;
    size_t index = 0;
    size_t y = 0;
    do {
        size_t x = 0;
        for (size_t i = 0; i < side; ++i) {
            cells[index] = cell_parse(line[i]);
            if (cell_is_needed(&cells[index])) ++needed;
            if (y == 0) cells[index].conns[UP] = NO;
            if (y == side - 1) cells[index].conns[DOWN] = NO;
            if (x == 0) cells[index].conns[LEFT] = NO;
            if (x == side - 1) cells[index].conns[RIGHT] = NO;
            ++index;
            ++x;
        }
        ++y;
    } while(getline(&line, &n, input) != -1 && strlen(line));
    free(line);

    if (index != side * side) {
        fprintf(stderr, "not a square\n");
        return NULL;
    }
    grid_t *grid = malloc(sizeof(grid_t));
    grid->cells = cells;
    grid->side = side;
    grid->needed = needed;
    return grid;
}

grid_t *grid_clone(grid_t *grid) {
    grid_t *new_grid = malloc(sizeof(grid_t));
    new_grid->cells = malloc(sizeof(cell_t) * grid->side * grid->side);
    memcpy(new_grid->cells, grid->cells, sizeof(cell_t) * grid->side * grid->side);
    new_grid->side = grid->side;
    new_grid->needed = grid->needed;
    return new_grid;
}

void grid_free(grid_t *grid) {
    free(grid->cells);
    free(grid);
}

bool grid_set(grid_t *grid, int x, int y, int dir, msotristateenum_t value) {
    cell_t *cell = &grid->cells[(y * grid->side) + x];
    if (cell->conns[dir] == value) return false;
    cell->conns[dir] = value;

    int yeses = 0;
    int nos = 0;
    for (int d = 0; d < DIRS; ++d) {
        if (cell->conns[d] == YES) ++yeses;
        if (cell->conns[d] == NO) ++nos;
    }
    for (int d = 0; d < DIRS; ++d) {
        if (yeses == 2 && cell->conns[d] != YES) cell->conns[d] = NO;
        if (nos == 2 && cell->conns[d] != NO) cell->conns[d] = YES;
    }
    return true;
}

cell_t *grid_get(grid_t *grid, int x, int y) {
    if (x < 0 || y < 0 || x >= grid->side || y >= grid->side) {
        return &CELL_BLOCK;
    }
    return &grid->cells[(y * grid->side) + x];
}

void grid_display_stats(grid_t *grid) {
    uint64_t fully_solved = 0;
    uint64_t partially_solved = 0;
    uint64_t unsolved = 0;
    for (int y = 0; y < grid->side; ++y) {
        for (int x = 0; x < grid->side; ++x) {
            cell_t *cell = grid_get(grid, x, y);
            printf("%c", cell_print(cell));
            if (!cell_is_needed(cell)) continue;
            int counts = cell_conn_count(cell);
            if (counts > 2) {
                fprintf(stderr, "invalid cell\n");
                exit(1);
            }

            if (counts == 2) {
                ++fully_solved;
            } else if (counts == 1) {
                ++partially_solved;
            } else {
                ++unsolved;
            }
        }
        printf("\n");
    }
    printf("    fully solved: %zu\n", fully_solved);
    printf("    partially solved: %zu\n", partially_solved);
    printf("    unsolved: %zu\n", unsolved);
}

bool grid_try_fill_simple(grid_t *grid) {
    bool changed = false;
    for (int y = 0; y < grid->side; ++y) {
        for (int x = 0; x < grid->side; ++x) {
            for (dir_t dir = 0; dir < DIRS; ++dir) {
                cell_t *neighbor = grid_get(grid, x + dir_dx(dir), y + dir_dy(dir));
                if (neighbor->conns[dir_flip(dir)] != MAYBE) {
                    changed |= grid_set(grid, x, y, dir, neighbor->conns[dir_flip(dir)]);
                }
            }
        }
    }
    return changed;
}

void grid_fill_simple(grid_t *grid) {
    while(grid_try_fill_simple(grid));
}

bool grid_travel_to(grid_t *grid, int start_x, int start_y, int end_x, int end_y, size_t *distance) {
    int x = start_x;
    int y = start_y;
    *distance = 0;
    dir_t last_dir = DIRS;
    do {
        cell_t *cell = grid_get(grid, x, y);
        dir_t dir;
        for (dir = 0; dir < DIRS; ++dir) {
            if (cell->conns[dir] == YES && dir_flip(dir) != last_dir) break;
        }
        if (dir == DIRS) return false; // no connections

        x += dir_dx(dir);
        y += dir_dy(dir);
        last_dir = dir;
        *distance += 1;
    } while (x != end_x || y != end_y);
    return true;
}

bool grid_try_eliminate_loops(grid_t *grid) {
    bool changed = false;
    size_t max_distance = 0;
    for (int y = 0; y < grid->side; ++y) {
        for (int x = 0; x < grid->side; ++x) {
            cell_t *cell = grid_get(grid, x, y);
            for (int dir = 0; dir < DIRS; ++dir) {
                if (cell->conns[dir] != MAYBE) continue;
                int end_x = x + dir_dx(dir);
                int end_y = y + dir_dy(dir);
                size_t distance;
                if (grid_travel_to(grid, x, y, end_x, end_y, &distance) && distance < grid->needed) {
                    if (distance > max_distance) max_distance = distance;
                    grid_set(grid, x, y, dir, NO);
                    grid_set(grid, end_x, end_y, dir_flip(dir), NO);
                    changed = true;
                }
            }
        }
    }
    return changed;
}

bool grid_find_incomplete(grid_t *grid, int *inc_x, int *inc_y, dir_t *inc_dir) {
    for (int y = 0; y < grid->side; ++y) {
        for (int x = 0; x < grid->side; ++x) {
            cell_t *cell = grid_get(grid, x, y);
            for (dir_t dir = 0; dir < DIRS; ++dir) {
                if (cell->conns[dir] == MAYBE) {
                    *inc_x = x;
                    *inc_y = y;
                    *inc_dir = dir;
                    return true;
                }
            }
        }
    }
    return false;
}

bool grid_is_connected(grid_t *grid) {
    for (int y = 0; y < grid->side; ++y) {
        for (int x = 0; x < grid->side; ++x) {
            cell_t *cell = grid_get(grid, x, y);
            dir_t dir;
            for (dir = 0; dir < DIRS; ++dir) {
                if (cell->conns[dir] == YES) break;
            }
            if (dir == DIRS) continue;
            size_t distance;
            if (!grid_travel_to(grid, x, y, x, y, &distance)) return false;
            return distance == grid->needed;
        }
    }
    return false;
}

bool grid_fill(grid_t *grid) {
    while (grid_try_fill_simple(grid) || grid_try_eliminate_loops(grid));
    int x, y;
    dir_t dir;
    if (grid_find_incomplete(grid, &x, &y, &dir)) {
        // fuckin... guess, I guess
        grid_t *guess = grid_clone(grid);
        grid_set(guess, x, y, dir, YES);
        if (grid_fill(guess)) {
            memcpy(grid->cells, guess->cells, sizeof(cell_t) * grid->side * grid->side);
            grid_free(guess);
            return true;
        }
        grid_free(guess);

        guess = grid_clone(grid);
        grid_set(guess, x, y, dir, NO);
        if (grid_fill(guess)) {
            memcpy(grid->cells, guess->cells, sizeof(cell_t) * grid->side * grid->side);
            grid_free(guess);
            return true;
        }
        grid_free(guess);

        return false;
    } else {
        return grid_is_connected(grid);
    }
}

uint64_t cell_base_print_time(cell_t *cell) {
    if (cell->conns[UP] == YES && cell->conns[DOWN] == YES) return 2;
    if (cell->conns[LEFT] == YES && cell->conns[RIGHT] == YES) return 3;
    if (cell->conns[DOWN] == YES && cell->conns[RIGHT] == YES) return 5;
    if (cell->conns[DOWN] == YES && cell->conns[LEFT] == YES) return 7;
    if (cell->conns[UP] == YES && cell->conns[RIGHT] == YES) return 11;
    if (cell->conns[UP] == YES && cell->conns[LEFT] == YES) return 13;
    return 0;
}

uint64_t grid_print_time(grid_t *grid) {
    uint64_t total = 0;
    for (int y = 0; y < grid->side; ++y) {
        for (int x = 0; x < grid->side; ++x) {
            cell_t *cell = grid_get(grid, x, y);
            total += cell_base_print_time(cell) * (1 + y + x * 1000);
        }
    }
    return total;
}

uint64_t part1(FILE *input) {
    grid_t *grid = grid_parse(input);
    if (!grid) return 0;
    grid_fill_simple(grid);
    uint64_t result = grid_print_time(grid);
    grid_free(grid);
    return result;
}

uint64_t part2(FILE *input) {
    grid_t *grid = grid_parse(input);
    if (!grid) return 0;
    grid_fill(grid);
    uint64_t result = grid_print_time(grid);
    grid_free(grid);
    return result;
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    uint64_t result;
    result = part1(input);
    printf("part 1: %zu\n", result);
    if (reset_input(input)) return 1;
    result = part2(input);
    printf("part 2: %zu\n", result);

    return close_input(input);
}
