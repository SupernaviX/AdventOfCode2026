#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "../utils.h"

typedef struct Grid {
    char *tiles;
    uint32_t side;
} Grid;

bool grid_has_tree(Grid *grid, int x, int y) {
    if (x < 0 || x >= grid->side || y < 0 || y >= grid->side) {
        return false;
    }
    return grid->tiles[(y * grid->side) + x] == '#';
}

Grid parse_grid(FILE *input) {
    Grid grid = {
        .tiles = NULL,
        .side = 0,
    };
    char *line = NULL;
    size_t n = 0;
    ssize_t len;
    if ((len = getline(&line, &n, input)) == -1) {
        perror("could not read line\n");
        return grid;
    }
    
    grid.side = len - 1;
    grid.tiles = malloc(grid.side * grid.side);
    char *tiles = grid.tiles;
    do {
        for (int i = 0; i < grid.side; ++i) {
            *tiles++ = line[i];
        }
        len = getline(&line, &n, input);
    } while (len != -1);

    return grid;
}

uint32_t part1(FILE *input) {
    Grid grid = parse_grid(input);
    if (!grid.tiles) return 0;

    uint32_t squares = 0;
    for (int x = 0; x < grid.side; ++x) {
        for (int y = 0; y < grid.side; ++y) {
            if (!grid_has_tree(&grid, x, y)) continue;
            int max_bound = grid.side - (x < y ? y : x);
            for (int size = 1; size < max_bound; ++size) {
                if (grid_has_tree(&grid, x, y + size) &&
                    grid_has_tree(&grid, x + size, y) &&
                    grid_has_tree(&grid, x + size, y + size)) {
                    squares += 1;
                }
            }
        }
    }

    free(grid.tiles);
    return squares;
}


uint32_t part2(FILE *input) {
    Grid grid = parse_grid(input);
    if (!grid.tiles) return 0;

    uint32_t squares = 0;
    for (int x = 0; x < grid.side; ++x) {
        for (int y = 0; y < grid.side; ++y) {
            if (!grid_has_tree(&grid, x, y)) continue;
            for (int size = 1; size < grid.side; ++size) {
                for (int dx = 1; dx <= size; ++ dx) {
                    int dy = size - dx;
                    if (grid_has_tree(&grid, x + dx, y + dy) &&
                        grid_has_tree(&grid, x - dy, y + dx) &&
                        grid_has_tree(&grid, x - dy + dx, y + dx + dy)) {
                            squares += 1;
                        }
                }
            }
        }
    }

    free(grid.tiles);
    return squares;
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    printf("part 1: %d\n", part1(input));
    if (reset_input(input)) return 1;
    printf("part 2: %d\n", part2(input));

    return close_input(input);
}