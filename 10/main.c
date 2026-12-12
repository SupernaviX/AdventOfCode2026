#include "../utils.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef enum cell_t {
    PATH,
    CRYSTAL,
    SHELTER,
} cell_t;

typedef struct coords_t {
    int x;
    int y;
} coords_t;

typedef struct grid_t {
    cell_t *cells;
    size_t width;
    size_t height;
    coords_t *bots;
    size_t bots_len;
} grid_t;

typedef struct grids_t {
    grid_t **grids;
    size_t len;
} grids_t;

grid_t *grid_parse(FILE *input) {
    char *line = NULL;
    size_t n = 0;
    size_t cells_cap = 8;
    cell_t *cells = malloc(sizeof(cell_t) * cells_cap);
    size_t bots_cap = 8;
    coords_t *bots = malloc(sizeof(coords_t) * bots_cap);
    size_t bots_len = 0;

    size_t width = 0;
    size_t height = 0;
    size_t index = 0;
    while (getline(&line, &n, input) != -1 && strlen(line) >= width) {
        if (!width) width = strchr(line, '\n') - line;
        ++height;
        while (cells_cap < width * height) {
            cells_cap *= 2;
            cells = realloc(cells, sizeof(cell_t) * cells_cap);
        }

        for (int x = 0; x < width; ++x) {
            char c = line[x];
            if (c == '#') {
                cells[index] = CRYSTAL;
            } else if (c == 'S') {
                cells[index] = SHELTER;
            } else if (c == '@') {
                if (bots_len == bots_cap) {
                    bots_cap *= 2;
                    bots = realloc(bots, sizeof(coords_t) * bots_cap);
                }
                bots[bots_len].x = x;
                bots[bots_len].y = height - 1;
                ++bots_len;
                cells[index] = PATH;
            } else {
                cells[index] = PATH;
            }
            ++index;
        }
    }
    free(line);
    if (!width) {
        free(cells);
        free(bots);
        return NULL;
    }

    grid_t *grid = malloc(sizeof(grid_t));
    grid->cells = cells;
    grid->width = width;
    grid->height = height;
    grid->bots = bots;
    grid->bots_len = bots_len;
    return grid;
}

void grid_free(grid_t *grid) {
    free(grid->bots);
    free(grid->cells);
    free(grid);
}

cell_t grid_cell(grid_t *grid, int x, int y) {
    if (x < 0 || y < 0 || x >= grid->width || y >= grid->height) {
        return CRYSTAL;
    }
    return grid->cells[(y * grid->width) + x];
}

grids_t *grids_parse(FILE *input) {
    size_t len = 0;
    size_t cap = 8;
    grid_t **grids = malloc(sizeof(grid_t*) * cap);
    grid_t *grid;
    while((grid = grid_parse(input))) {
        if (len == cap) {
            cap *= 2;
            grids = realloc(grids, sizeof(grid_t*) * cap);
        }
        grids[len] = grid;
        ++len;
    }
    grids_t *result = malloc(sizeof(grids_t));
    result->grids = grids;
    result->len = len;
    return result;
}

void grids_free(grids_t *grids) {
    for (int i = 0; i < grids->len; ++i) {
        grid_free(grids->grids[i]);
    }
    free(grids->grids);
    free(grids);
}

typedef enum dir_t {
    RIGHT,
    DOWN,
    LEFT,
    UP,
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

typedef struct move_t {
    size_t distance;
    coords_t coords;
} move_t;

size_t move_pack(coords_t coords, size_t distance) {
    return (distance << 32) | (coords.x << 16) | (coords.y);
}

move_t move_unpack(size_t packed) {
    size_t distance = packed >> 32;
    coords_t coords = {
        .x = (packed >> 16) & 0xfff,
        .y = (packed & 0xffff),
    };
    move_t move = {
        .distance = distance,
        .coords = coords,
    };
    return move;
}

uint64_t grid_solve_bot(grid_t *grid, size_t bot) {
    ringbuf_t *queue = ringbuf_init(65536);
    ringbuf_push_back(queue, move_pack(grid->bots[bot], 0));

    ssize_t *dists = malloc(sizeof(ssize_t) * grid->width * grid->height);
    for (int i = 0; i < grid->width * grid->height; ++i) {
        dists[i] = -1;
    }

    while (!ringbuf_empty(queue)) {
        move_t move = move_unpack(ringbuf_pop_front(queue));
        size_t loc = (move.coords.y * grid->width) + move.coords.x;
        if (dists[loc] != -1) continue;
        dists[loc] = move.distance;
        if (grid_cell(grid, move.coords.x, move.coords.y) == SHELTER) {
            ringbuf_free(queue);
            free(dists);
            return move.distance;
        }

        for (int dir = 0; dir < DIRS; ++dir) {
            coords_t new_coords = {
                .x = move.coords.x + dir_dx(dir),
                .y = move.coords.y + dir_dy(dir),
            };
            if (grid_cell(grid, new_coords.x, new_coords.y) == CRYSTAL) continue;
            size_t loc = (new_coords.y * grid->width) + new_coords.x;
            if (dists[loc] != -1) continue;
            ringbuf_push_back(queue, move_pack(new_coords, move.distance + 1));
        }
    }
    return 0;
}

uint64_t grid_solve(grid_t *grid) {
    uint64_t instructions = 0;
    for (int i = 0; i < grid->bots_len; ++i) {
        instructions += grid_solve_bot(grid, i);
    }
    return instructions;
}

uint64_t grids_solve(grids_t *grids) {
    uint64_t product = 1;
    for (int i = 0; i < grids->len; ++i) {
        product *= grid_solve(grids->grids[i]);
    }
    return product;
}

typedef struct searchstate_t {
    ssize_t *scores; // distances from each point to a goal
    size_t width;
    size_t height;
} searchstate_t;

searchstate_t *searchstate_build(grid_t *grid) {
    ssize_t *scores = malloc(sizeof(ssize_t) * grid->width * grid->height);
    ringbuf_t *frontier = ringbuf_init(65536);

    for (int i = 0; i < grid->width * grid->height; ++i) {
        scores[i] = -1;
        int x = i % grid->width;
        int y = i / grid->width;
        if (grid_cell(grid, x, y) == SHELTER) {
            ringbuf_push_back(frontier, move_pack((coords_t){.x = x, .y = y}, 0));
        }
    }

    while(!ringbuf_empty(frontier)) {
        move_t move = move_unpack(ringbuf_pop_front(frontier));
        size_t loc = (move.coords.y * grid->width) + move.coords.x;
        if (scores[loc] != -1) continue;
        scores[loc] = move.distance;

        for (int dir = 0; dir < DIRS; ++dir) {
            coords_t new_coords = {
                .x = move.coords.x + dir_dx(dir),
                .y = move.coords.y + dir_dy(dir),
            };
            if (grid_cell(grid, new_coords.x, new_coords.y) == CRYSTAL) continue;
            size_t loc = (new_coords.y * grid->width) + new_coords.x;
            if (scores[loc] != -1) continue;
            ringbuf_push_back(frontier, move_pack(new_coords, move.distance + 1));
        }
    }

    ringbuf_free(frontier);

    searchstate_t *searchstate = malloc(sizeof(searchstate_t));
    searchstate->scores = scores;
    searchstate->width = grid->width;
    searchstate->height = grid->height;
    return searchstate;
}

void searchstate_free(searchstate_t *searchstate) {
    free(searchstate->scores);
    free(searchstate);
}

ssize_t searchstate_score(searchstate_t *searchstate, int x, int y) {
    return searchstate->scores[y * searchstate->width + x];
}

typedef struct positions_t {
    coords_t *coords;
    size_t len;
} positions_t;

positions_t *positions_init(size_t len) {
    positions_t *positions = malloc(sizeof(positions_t));
    positions->coords = malloc(sizeof(coords_t) * len);
    positions->len = len;
    return positions;
}

void positions_free(positions_t *positions) {
    free(positions->coords);
    free(positions);
}

uint64_t positions_hash(positions_t *positions) {
    uint64_t hash = positions->len;
    for (int i = 0; i < positions->len; ++i) {
        hash = hash * 37 + positions->coords[i].x;
        hash = hash * 37 + positions->coords[i].y;
    }
    return hash;
}

bool positions_eq(positions_t *lhs, positions_t *rhs) {
    if (lhs->len != rhs->len) return false;
    return !memcmp(lhs->coords, rhs->coords, lhs->len * sizeof(coords_t));
}

int positions_score(positions_t *positions, searchstate_t *searchstate) {
    int score = 0;
    for (int i = 0; i < positions->len; ++i) {
        int new_score = searchstate_score(searchstate, positions->coords[i].x, positions->coords[i].y);
        if (score < new_score) score = new_score;
    }
    return score;
}

typedef struct hashset_bots_t {
    positions_t **elements;
    size_t size;
    size_t capacity;
} hashset_bots_t;

hashset_bots_t *hashset_bots_init(size_t capacity) {
    positions_t **elements = calloc(capacity, sizeof(positions_t*));
    hashset_bots_t *hashset_bots = malloc(sizeof(hashset_bots_t));
    hashset_bots->elements = elements;
    hashset_bots->size = 0;
    hashset_bots->capacity = capacity;
    return hashset_bots;
}

void hashset_bots_free(hashset_bots_t *hashset_bots) {
    for (size_t i = 0; i < hashset_bots->capacity; ++i) {
        positions_t *positions = hashset_bots->elements[i];
        if (positions) positions_free(positions);
    }
    free(hashset_bots->elements);
    free(hashset_bots);
}

bool hashset_bots_add(hashset_bots_t *hashset_bots, positions_t *positions) {
    if (hashset_bots->size >= hashset_bots->capacity / 4) {
        positions_t **old_elements = hashset_bots->elements;
        size_t old_capacity = hashset_bots->capacity;
        hashset_bots->capacity *= 2;
        hashset_bots->size = 0;
        hashset_bots->elements = calloc(hashset_bots->capacity, sizeof(positions_t*));
        for (int i = 0; i < old_capacity; ++i) {
            if (old_elements[i]) {
                if (!hashset_bots_add(hashset_bots, old_elements[i])) {
                    exit(1);
                }
            }
        }
        free(old_elements);
    }
    uint64_t hash = positions_hash(positions) % hashset_bots->capacity;
    size_t insert_at = hash;
    while (hashset_bots->elements[insert_at]) {
        if (positions_eq(hashset_bots->elements[insert_at], positions)) {
            positions_free(positions);
            return false;
        }
        if (++insert_at == hashset_bots->capacity) insert_at = 0;
    }
    hashset_bots->elements[insert_at] = positions;
    hashset_bots->size += 1;
    return true;
}

bool hashset_bots_has(hashset_bots_t *hashset_bots, positions_t *positions) {
    uint64_t hash = positions_hash(positions) % hashset_bots->capacity;
    size_t insert_at = hash;
    while (hashset_bots->elements[insert_at]) {
        if (positions_eq(hashset_bots->elements[insert_at], positions)) {
            return true;
        }
        if (++insert_at == hashset_bots->capacity) insert_at = 0;
    }
    return false;
}

typedef struct broadcast_move_t {
    positions_t *positions;
    size_t distance;
} broadcast_move_t;

ssize_t broadcast_move_compare(broadcast_move_t *lhs, broadcast_move_t *rhs, searchstate_t *searchstate) {
    //ssize_t left_score = lhs->distance + positions_score(lhs->positions, searchstate);
    //ssize_t right_score = rhs->distance + positions_score(rhs->positions, searchstate);
    return lhs->distance - rhs->distance;
    //return left_score - right_score;
}

bool broadcast_move_next(broadcast_move_t *move, dir_t dir, broadcast_move_t *next, searchstate_t *searchstate) {
    bool worthit = false;
    for (int i = 0; i < move->positions->len; ++i) {
        int old_x = move->positions->coords[i].x;
        int old_y = move->positions->coords[i].y;
        int new_x = old_x + dir_dx(dir);
        int new_y = old_y + dir_dy(dir);
        ssize_t new_score = searchstate_score(searchstate, new_x, new_y);
        if (new_score != -1) {
            worthit = true;
            break;
        }
    }
    if (!worthit) return false;
    next->positions = positions_init(move->positions->len);
    for (int i = 0; i < move->positions->len; ++i) {
        int old_x = move->positions->coords[i].x;
        int old_y = move->positions->coords[i].y;
        int new_x = old_x + dir_dx(dir);
        int new_y = old_y + dir_dy(dir);
        if (searchstate_score(searchstate, new_x, new_y) == -1) {
            next->positions->coords[i].x = old_x;
            next->positions->coords[i].y = old_y;
        } else {
            next->positions->coords[i].x = new_x;
            next->positions->coords[i].y = new_y;
        }
    }
    next->distance = move->distance + 1;
    return true;
}

// min heap
typedef struct broadcast_queue_t {
    broadcast_move_t *items;
    size_t len;
    size_t capacity;
} broadcast_queue_t;

broadcast_queue_t *broadcast_queue_init(size_t capacity) {
    broadcast_move_t *items = malloc(sizeof(broadcast_move_t) * capacity);
    broadcast_queue_t *queue = malloc(sizeof(broadcast_queue_t));
    queue->items = items;
    queue->len = 0;
    queue->capacity = capacity;
    return queue;
}

void broadcast_queue_free(broadcast_queue_t *queue) {
    free(queue->items);
    free(queue);
}

bool broadcast_queue_empty(broadcast_queue_t *queue) {
    return !queue->len;
}

ssize_t broadcast_queue_compare(broadcast_queue_t *queue, size_t lhs, size_t rhs, searchstate_t *searchstate) {
    return broadcast_move_compare(&queue->items[lhs], &queue->items[rhs], searchstate);
}

void broadcast_queue_swap(broadcast_queue_t *queue, size_t top, size_t bottom) {
    broadcast_move_t tmp = queue->items[bottom];
    queue->items[bottom] = queue->items[top];
    queue->items[top] = tmp;
}

void broadcast_queue_push(broadcast_queue_t *queue, broadcast_move_t move, searchstate_t *searchstate) {
    if (queue->len == queue->capacity) {
        queue->capacity *= 2;
        queue->items = realloc(queue->items, sizeof(broadcast_move_t) * queue->capacity);
    }
    size_t index = queue->len;
    queue->items[index] = move;
    ++queue->len;

    while (index && broadcast_queue_compare(queue, index / 2, index, searchstate) > 0) {
        broadcast_queue_swap(queue, index / 2, index);
        index /= 2;
    }
}

broadcast_move_t broadcast_queue_pop(broadcast_queue_t *queue, searchstate_t *searchstate) {
    broadcast_move_t result = queue->items[0];
    queue->items[0] = queue->items[queue->len - 1];
    --queue->len;

    size_t index = 0;
    while (index < queue->len) {
        size_t lhs = index * 2 + 1;
        size_t rhs = lhs + 1;
        if (lhs >= queue->len) break;
        if (lhs == queue->len - 1) {
            broadcast_queue_swap(queue, index, lhs);
            break;
        }
        if (broadcast_queue_compare(queue, lhs, rhs, searchstate) < 0) {
            broadcast_queue_swap(queue, index, lhs);
            index = lhs;
        } else {
            broadcast_queue_swap(queue, index, rhs);
            index = rhs;
        }
    }
    return result;
}

uint64_t grid_solve_broadcast(grid_t *grid) {
    searchstate_t *searchstate = searchstate_build(grid);
    hashset_bots_t *seen = hashset_bots_init(512);
    broadcast_queue_t *frontier = broadcast_queue_init(1024 * 1024 * 1024);
    uint64_t result = 0;

    positions_t *start = positions_init(grid->bots_len);
    for (int i = 0; i < grid->bots_len; ++i) {
        start->coords[i] = grid->bots[i];
    }
    broadcast_queue_push(frontier, (broadcast_move_t){.positions = start, .distance = 0}, searchstate);

    while (!broadcast_queue_empty(frontier)) {
        broadcast_move_t move = broadcast_queue_pop(frontier, searchstate);
        if (!hashset_bots_add(seen, move.positions)) continue;
        if (positions_score(move.positions, searchstate) == 0) {
            result = move.distance;
            goto done;
        }

        for (int dir = 0; dir < DIRS; ++dir) {
            broadcast_move_t next;
            if (!broadcast_move_next(&move, dir, &next, searchstate)) continue;
            if (hashset_bots_has(seen, next.positions)) {
                positions_free(next.positions);
                continue;
            }
            broadcast_queue_push(frontier, next, searchstate);
        }
    }

done:
    while(!broadcast_queue_empty(frontier)) {
        positions_free(broadcast_queue_pop(frontier, searchstate).positions);
    }
    broadcast_queue_free(frontier);
    hashset_bots_free(seen);
    searchstate_free(searchstate);
    return result;
}

uint64_t grids_solve_broadcast(grids_t *grids) {
    uint64_t product = 1;
    for (int i = 0; i < grids->len; ++i) {
        product *= grid_solve_broadcast(grids->grids[i]);
    }
    return product;
}

uint64_t part1(FILE *input) {
    grids_t *grids = grids_parse(input);
    uint64_t result = grids_solve(grids);
    grids_free(grids);
    return result;
}

uint64_t part2(FILE *input) {
    grids_t *grids = grids_parse(input);
    uint64_t result = grids_solve_broadcast(grids);
    grids_free(grids);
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
