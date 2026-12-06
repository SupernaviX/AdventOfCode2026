#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "../utils.h"

#define MAX_NODES 2027

typedef struct node_t {
    size_t edges[4];
    size_t edgeslen;
} node_t;

typedef struct grid_t {
    node_t nodes[MAX_NODES];
} grid_t;

typedef struct path_t {
    size_t *nodes;
    size_t len;
} path_t;

bool parse_grid(FILE *input, grid_t *grid) {
    char *line = NULL;
    size_t n = 0;

    for (int i = 0; i < MAX_NODES; ++i) {
        grid->nodes[i].edgeslen = 0;
    }
    while (getline(&line, &n, input) != -1) {
        char *rest;
        char *next;
        size_t from = strtol(line, &rest, 10);
        if (!from) {
            fprintf(stderr, "could not parse line\n");
            return false;
        }

        do {
            ++rest;
            size_t to = strtol(rest, &next, 10);
            if (!to) {
                fprintf(stderr, "could not parse line\n");
                return false;
            }
            grid->nodes[from].edges[grid->nodes[from].edgeslen] = to;
            ++grid->nodes[from].edgeslen;
            grid->nodes[to].edges[grid->nodes[to].edgeslen] = from;
            ++grid->nodes[to].edgeslen;
            rest = next;
        } while (*rest == ',');
    }
    return true;
}

path_t traverse_grid(grid_t *grid, size_t from, size_t to) {
    path_t path = {
        .nodes = NULL,
        .len = 0,
    };

    size_t predecessors[MAX_NODES] = { 0 };
    ringbuf_t *frontier = ringbuf_init(MAX_NODES);
    ringbuf_push_back(frontier, from);

    predecessors[from] = from;
    while (!ringbuf_empty(frontier)) {
        size_t curr = ringbuf_pop_front(frontier);
        for (int i = 0; i < grid->nodes[curr].edgeslen; ++i) {
            size_t next = grid->nodes[curr].edges[i];
            if (predecessors[next]) continue;
            predecessors[next] = curr;
            if (next == to) {
                // found it

                size_t capacity = 8;
                path.nodes = malloc(sizeof(size_t) * capacity);

                size_t node = to;
                while (node != from) {
                    if (path.len == capacity) {
                        capacity *= 2;
                        path.nodes = realloc(path.nodes, sizeof(size_t) * capacity);
                    }
                    path.nodes[path.len++] = node;
                    node = predecessors[node];
                }
                if (path.len == capacity) {
                    capacity *= 2;
                    path.nodes = realloc(path.nodes, sizeof(size_t) * capacity);
                }
                path.nodes[path.len++] = from;

                ringbuf_free(frontier);
                return path;
            }
            ringbuf_push_back(frontier, next);
        }
    }

    fprintf(stderr, "path not found\n");
    ringbuf_free(frontier);
    return path;
}

uint32_t part1(FILE *input) {
    grid_t *grid = malloc(sizeof(grid_t));
    if (!parse_grid(input, grid)) return 0;

    size_t corners[4];
    size_t cornerslen = 0;
    for (int i = 0; i < MAX_NODES; ++i) {
        if (grid->nodes[i].edgeslen == 2) {
            corners[cornerslen] = i;
            ++cornerslen;
        }
    }

    path_t trails[6];
    int i = 0;
    for (int from = 0; from < 4; ++from) {
        for (int to = from + 1; to < 4; ++to) {
            trails[i] = traverse_grid(grid, corners[from], corners[to]);
            ++i;
        }
    }
    size_t diagtraillen = 0;
    for (int i = 0; i < 6; ++i) {
        if (trails[i].len > diagtraillen) {
            diagtraillen = trails[i].len;
        }
    }
    
    size_t midpoints[4];
    size_t midpointslen = 0;
    for (int i = 0; i < 6; ++i) {
        if (trails[i].len < diagtraillen) {
            midpoints[midpointslen++] = trails[i].nodes[trails[i].len / 2];
        }
        free(trails[i].nodes);
    }

    i = 0;
    for (int from = 0; from < 4; ++from) {
        for (int to = from + 1; to < 4; ++to) {
            trails[i++] = traverse_grid(grid, midpoints[from], midpoints[to]);
        }
    }

    size_t centers[6];
    size_t centerslen = 0;
    uint32_t result;
    for (int i = 0; i < 6; ++i) {
        size_t center = trails[i].nodes[trails[i].len / 2];
        bool seen = false;
        for (int j = 0; j < centerslen; ++j) {
            if (centers[j] == center) seen = true;
        }
        if (seen) {
            result = center;
        } else {
            centers[centerslen++] = center;
        }
        free(trails[i].nodes);
    }

    free(grid);
    return result;
}

typedef struct coords_t {
    int x;
    int y;
} coords_t;

typedef struct map_t {
    coords_t coords[MAX_NODES];
} map_t;

map_t assign_coords(grid_t *grid, path_t *left, bool reverse) {
    map_t result = { 0 };

    size_t *column = malloc(sizeof(size_t) * left->len);
    for (int i = 0; i < left->len; ++i) {
        column[i] = reverse ? left->nodes[left->len - (i + 1)] : left->nodes[i];
        result.coords[column[i]].x = 1;
        result.coords[column[i]].y = i + 1;
    }
    for (int x = 1; x < left->len; ++x) {
        for (int y = 0; y < left->len; ++y) {
            size_t from = column[y];
            size_t to = 0;
            for (int e = 0; e < grid->nodes[from].edgeslen; ++e) {
                size_t edge = grid->nodes[from].edges[e];
                if (result.coords[edge].x || result.coords[edge].y) continue;
                to = edge;
                break;
            }
            if (!to) {
                fprintf(stderr, "something is ambiguous\n");
                free(column);
                return result;
            }
            
            result.coords[to].x = x + 1;
            result.coords[to].y = y + 1;
            column[y] = to;
        }
    }

    free(column);
    return result;
}

coords_t part2(FILE *input) {
    grid_t *grid = malloc(sizeof(grid_t));
    coords_t result = {0};
    if (!parse_grid(input, grid)) return result;

    size_t corners[4];
    size_t cornerslen = 0;
    for (int i = 0; i < MAX_NODES; ++i) {
        if (grid->nodes[i].edgeslen == 2) {
            corners[cornerslen] = i;
            ++cornerslen;
        }
    }

    path_t trails[6];
    int i = 0;
    for (int from = 0; from < 4; ++from) {
        for (int to = from + 1; to < 4; ++to) {
            trails[i] = traverse_grid(grid, corners[from], corners[to]);
            ++i;
        }
    }
    size_t diagtraillen = 0;
    for (int i = 0; i < 6; ++i) {
        if (trails[i].len > diagtraillen) {
            diagtraillen = trails[i].len;
        }
    }

    for (int i = 0; i < 6; ++i) {
        if (trails[i].len == diagtraillen) continue;
        for (int reverse = 0; reverse < 2; ++reverse) {
            map_t map = assign_coords(grid, &trails[i], reverse);

            // id 1 must be at 47, 30
            // id 2 must be at 29, 59
            // id 3 must be at 56, 35

            // the grid doesn't start at point 0, 0, so we don't know the exact coords of anything yet.
            // but we can check if the _relative_ coords are correct, and if so find out the rest from that.

            if (
                (map.coords[2].x - map.coords[1].x == 29 - 47) &&
                (map.coords[2].y - map.coords[1].y == 59 - 30) &&
                (map.coords[3].x - map.coords[1].x == 56 - 47) &&
                (map.coords[3].y - map.coords[1].y == 35 - 30)
            ) {
                int dx = 47 - map.coords[1].x;
                int dy = 30 - map.coords[1].y;

                result.x = map.coords[2026].x + dx;
                result.y = map.coords[2026].y + dy;
            }

        }

    }

    free(grid);
    return result;
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    printf("part 1: %d\n", part1(input));
    if (reset_input(input)) return 1;
    coords_t result = part2(input);
    printf("part 2: %d,%d\n", result.x, result.y);

    return close_input(input);
}
