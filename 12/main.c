#include "../utils.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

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

int dir_flip(dir_t dir) {
    switch (dir) {
        default: return DIRS;
        case UP: return DOWN;
        case DOWN: return UP;
        case LEFT: return RIGHT;
        case RIGHT: return LEFT;
    }
}

typedef struct room_t {
    char *recursive;
    bool *mundane;
} room_t;

typedef struct rooms_t {
    room_t rooms[256];
    size_t size;
} rooms_t;

rooms_t *rooms_parse(FILE *input) {
    char *line = NULL;
    size_t n = 0;

    rooms_t *rooms = calloc(1, sizeof(rooms_t));

    while (getline(&line, &n, input) != -1) {
        if (strncmp(line, "Room \"", 6)) break;
        uint8_t id = line[6];
        room_t *room = &rooms->rooms[id];

        if (getline(&line, &n, input) == -1) goto cleanup;

        int height = 0;
        do {
            if (getline(&line, &n, input) == -1) goto cleanup;
            rooms->size = strchr(line, '\n') - line;

            if (!room->recursive) room->recursive = malloc(rooms->size * rooms->size);

            memcpy(room->recursive + (height * rooms->size), line, rooms->size);

            ++height;
        } while (height < rooms->size);
        if (getline(&line, &n, input) == -1) goto cleanup;

        room->mundane = malloc(rooms->size * rooms->size);
        for (height = 0; height < rooms->size; ++height) {
            if (getline(&line, &n, input) == -1) goto cleanup;
            for (int x = 0; x < rooms->size; ++x) {
                room->mundane[height * rooms->size + x] = (line[x] == '#');
            }
        }
        if (getline(&line, &n, input) == -1) break;
        if (getline(&line, &n, input) == -1) break;
    }
    free(line);
    return rooms;

cleanup:
    free(line);
    for (int i = 0; i < 256; ++i) {
        if (rooms->rooms[i].recursive) free(rooms->rooms[i].recursive);
        if (rooms->rooms[i].mundane) free(rooms->rooms[i].mundane);
    }
    free(rooms);
    return NULL;
}

void rooms_free(rooms_t *rooms) {
    for (int i = 0; i < 256; ++i) {
        if (rooms->rooms[i].recursive) free(rooms->rooms[i].recursive);
        if (rooms->rooms[i].mundane) free(rooms->rooms[i].mundane);
    }
    free(rooms);
}

size_t move_pack(int x, int y, size_t distance) {
    return (x << 24) | (y << 16) | distance;
}

void move_unpack(size_t move, int *x, int *y, size_t *distance) {
    *x = (move >> 24) & 0xff;
    *y = (move >> 16) & 0xff;
    *distance = move  & 0xffff;
}

typedef struct coords_t {
    int x;
    int y;
} coords_t;

coords_t dir_pos(dir_t dir, size_t size) {
    coords_t coords;
    coords.x = (size / 2) + dir_dx(dir) * (size / 2);
    coords.y = (size / 2) + dir_dy(dir) * (size / 2);
    return coords;
}

typedef struct costs_t {
    ssize_t costs[16];
} costs_t;

typedef struct all_costs_t {
    costs_t costs[255];
} all_costs_t;

costs_t room_compute_mundane_costs(room_t *room, size_t size) {
    costs_t room_costs;
    for (dir_t dir = 0; dir < DIRS; ++dir) {
        ssize_t *costs = malloc(sizeof(ssize_t) * size * size);
        for (int i = 0; i < size * size; ++i) {
            costs[i] = -1;
        }
        
        ringbuf_t *frontier = ringbuf_init(65536);
        coords_t start = dir_pos(dir, size);
        ringbuf_push_back(frontier, move_pack(start.x, start.y, 0));

        while (!ringbuf_empty(frontier)) {
            coords_t coords;
            size_t distance;
            move_unpack(ringbuf_pop_front(frontier), &coords.x, &coords.y, &distance);
            if (costs[coords.y * size + coords.x] != -1) continue;
            costs[coords.y * size + coords.x] = distance;

            for (dir_t next = 0; next < DIRS; ++next) {
                int dx = coords.x + dir_dx(next);
                int dy = coords.y + dir_dy(next);
                if (dx < 0 || dx >= size || dy < 0 || dy >= size) continue;
                if (room->mundane[dy * size + dx]) continue;
                ringbuf_push_back(frontier, move_pack(dx, dy, distance + 1));
            }
        }

        ringbuf_free(frontier);

        for (int to = 0; to < DIRS; ++to) {
            coords_t end = dir_pos(to, size);
            room_costs.costs[(dir * 4) + to] = costs[end.y * size + end.x];
        }

        free(costs);
    }
    return room_costs;
}

all_costs_t rooms_compute_mundane_costs(rooms_t *rooms) {
    all_costs_t costs;
    for (int i = 0; i < 256; ++i) {
        room_t *room = &rooms->rooms[i];
        if (!room->mundane) continue;
        costs.costs[i] = room_compute_mundane_costs(room, rooms->size);
    }
    return costs;
}

__uint128_t rmove_pack(int x, int y, dir_t from, size_t distance) {
    return ((__uint128_t)from << 120) | ((__uint128_t)x << 112) | ((__uint128_t)y << 104) | (__uint128_t)distance;
}

void rmove_unpack(__uint128_t move, int *x, int *y, dir_t *from, size_t *distance) {
    *from = (move >> 120) & 0x3;
    *x = (move >> 112) & 0xff;
    *y = (move >> 104) & 0xff;
    *distance = move & (((__uint128_t)1 << 64) - 1);
}

costs_t room_compute_costs(room_t *room, size_t size, all_costs_t *lower_costs) {
    costs_t room_costs;
    for (int i = 0; i < 16; ++i) {
        room_costs.costs[i] = -1;
    }
    for (dir_t dir = 0; dir < DIRS; ++dir) {
        ssize_t *costs = malloc(sizeof(ssize_t) * size * size);
        for (int i = 0; i < size * size; ++i) {
            costs[i] = -1;
        }
        
        dringbuf_t *frontier = dringbuf_init(65536);
        coords_t start = dir_pos(dir, size);
        dringbuf_push_back(frontier, rmove_pack(start.x, start.y, dir, 0));

        while (!dringbuf_empty(frontier)) {
            coords_t coords;
            dir_t from;
            size_t distance;
            rmove_unpack(dringbuf_pop_front(frontier), &coords.x, &coords.y, &from, &distance);
            char map = room->recursive[coords.y * size + coords.x];
            if (costs[coords.y * size + coords.x] != -1) continue;
            costs[coords.y * size + coords.x] = distance;

            for (dir_t to = 0; to < DIRS; ++to) {
                if (dir == to) continue;
                coords_t end = dir_pos(to, size);
                if (coords.x != end.x || coords.y != end.y) continue;
                ssize_t cost_out = lower_costs->costs[map].costs[from * DIRS + to];
                if (cost_out != -1) {
                    room_costs.costs[dir * DIRS + to] = distance + cost_out;
                }
                break;
            }

            for (dir_t next = 0; next < DIRS; ++next) {
                if (next == from) continue;
                int dx = coords.x + dir_dx(next);
                int dy = coords.y + dir_dy(next);
                if (dx < 0 || dx >= size || dy < 0 || dy >= size) continue;
                ssize_t new_distance = lower_costs->costs[map].costs[from * DIRS + next];
                if (new_distance == -1) continue;
                dringbuf_push_back(frontier, rmove_pack(dx, dy, dir_flip(next), distance + new_distance + 1));
            }
        }

        dringbuf_free(frontier);

        free(costs);
    }
    return room_costs;
}

all_costs_t rooms_compute_costs(rooms_t *rooms, int level) {
    if (level == 0) return rooms_compute_mundane_costs(rooms);

    all_costs_t lower_costs = rooms_compute_costs(rooms, level - 1);
    all_costs_t costs;
    for (int i = 0; i < 256; ++i) {
        room_t *room = &rooms->rooms[i];
        if (!room->recursive) continue;
        costs.costs[i] = room_compute_costs(room, rooms->size, &lower_costs);
    }
    return costs;
}

uint64_t part1(FILE *input) {
    rooms_t *rooms = rooms_parse(input);
    if (!rooms) return 0;
    all_costs_t costs = rooms_compute_costs(rooms, 9);
    uint64_t result = costs.costs['T'].costs[LEFT * DIRS + RIGHT];
    rooms_free(rooms);
    return result;
}

int main(int argc, char **argv) {
    FILE *input = open_input(argc, argv);
    if (input == NULL) return 1;

    printf("part 1: %ld\n", part1(input));

    return close_input(input);
}
