#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Sorted i32 -> i32 map: logarithmic lookup, linear insertion/removal. */
typedef struct cp_map_i32_entry {
    int32_t key;
    int32_t value;
} cp_map_i32_entry;

typedef struct cp_map_i32_i32 {
    cp_map_i32_entry *data;
    size_t length;
    size_t capacity;
} cp_map_i32_i32;

static size_t cp_map_i32_i32_lower_bound(const cp_map_i32_i32 *map, int32_t key)
{
    size_t low = 0, high = map->length;
    while (low < high) {
        size_t middle = low + (high - low) / 2;
        if (map->data[middle].key < key) low = middle + 1;
        else high = middle;
    }
    return low;
}

/* Returns zero on allocation failure, leaving the map unchanged. */
static int cp_map_i32_i32_set(cp_map_i32_i32 *map, int32_t key, int32_t value)
{
    size_t pos, capacity, limit = SIZE_MAX / sizeof(cp_map_i32_entry);
    cp_map_i32_entry *data;
    if (!map || map->length > map->capacity || (map->length && !map->data)) return 0;
    pos = cp_map_i32_i32_lower_bound(map, key);
    if (pos < map->length && map->data[pos].key == key) {
        map->data[pos].value = value;
        return 1;
    }
    if (map->length == map->capacity) {
        if (map->capacity >= limit) return 0;
        if (!map->capacity) capacity = limit < 4 ? limit : 4;
        else if (map->capacity > limit / 2) capacity = limit;
        else capacity = map->capacity * 2;
        data = (cp_map_i32_entry *)realloc(map->data, capacity * sizeof(*data));
        if (!data) return 0;
        map->data = data;
        map->capacity = capacity;
    }
    memmove(map->data + pos + 1, map->data + pos,
            (map->length - pos) * sizeof(*map->data));
    map->data[pos].key = key;
    map->data[pos].value = value;
    ++map->length;
    return 1;
}

static int cp_map_i32_i32_get(const cp_map_i32_i32 *map, int32_t key, int32_t *out)
{
    size_t pos;
    if (!map || !out || map->length > map->capacity || (map->length && !map->data)) return 0;
    pos = cp_map_i32_i32_lower_bound(map, key);
    if (pos == map->length || map->data[pos].key != key) return 0;
    *out = map->data[pos].value;
    return 1;
}

static int cp_map_i32_i32_remove(cp_map_i32_i32 *map, int32_t key)
{
    size_t pos;
    if (!map || map->length > map->capacity || (map->length && !map->data)) return 0;
    pos = cp_map_i32_i32_lower_bound(map, key);
    if (pos == map->length || map->data[pos].key != key) return 0;
    memmove(map->data + pos, map->data + pos + 1,
            (map->length - pos - 1) * sizeof(*map->data));
    --map->length;
    return 1;
}

static void cp_map_i32_i32_dispose(cp_map_i32_i32 *map)
{
    if (!map) return;
    free(map->data);
    map->data = NULL;
    map->length = map->capacity = 0;
}

typedef cp_map_i32_i32 MapI32I32;

impl cp_map_i32_i32 {
    static inline bool insert(cp_map_i32_i32 *self, i32 key, i32 value) {
        return cp_map_i32_i32_set(self, key, value);
    }
    static inline bool lookup(const cp_map_i32_i32 *self, i32 key, i32 *out) {
        return cp_map_i32_i32_get(self, key, out);
    }
    static inline bool erase(cp_map_i32_i32 *self, i32 key) {
        return cp_map_i32_i32_remove(self, key);
    }
    static inline void release(cp_map_i32_i32 *self) {
        cp_map_i32_i32_dispose(self);
    }
}
