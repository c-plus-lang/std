#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Explicitly typed vector. Initialize with {0}; dispose when finished. */
typedef struct cp_vec_i32 {
    int32_t *data;
    size_t length;
    size_t capacity;
} cp_vec_i32;

static int cp_vec_i32_reserve(cp_vec_i32 *vec, size_t capacity)
{
    int32_t *data;
    if (!vec || vec->length > vec->capacity || (vec->capacity && !vec->data)) return 0;
    if (capacity <= vec->capacity) return 1;
    if (capacity > SIZE_MAX / sizeof(*data)) return 0;
    data = (int32_t *)realloc(vec->data, capacity * sizeof(*data));
    if (!data) return 0;
    vec->data = data;
    vec->capacity = capacity;
    return 1;
}

static int cp_vec_i32_push(cp_vec_i32 *vec, int32_t value)
{
    size_t capacity, limit = SIZE_MAX / sizeof(*vec->data);
    if (!vec || vec->length > vec->capacity || (vec->capacity && !vec->data)) return 0;
    if (vec->length == vec->capacity) {
        if (vec->capacity >= limit) return 0;
        if (!vec->capacity) capacity = limit < 4 ? limit : 4;
        else if (vec->capacity > limit / 2) capacity = limit;
        else capacity = vec->capacity * 2;
        if (!cp_vec_i32_reserve(vec, capacity)) return 0;
    }
    vec->data[vec->length++] = value;
    return 1;
}

static int cp_vec_i32_get(const cp_vec_i32 *vec, size_t index, int32_t *out)
{
    if (!vec || !out || vec->length > vec->capacity || index >= vec->length || !vec->data) return 0;
    *out = vec->data[index];
    return 1;
}

static int cp_vec_i32_pop(cp_vec_i32 *vec, int32_t *out)
{
    if (!vec || !out || vec->length > vec->capacity || !vec->length || !vec->data) return 0;
    *out = vec->data[--vec->length];
    return 1;
}

/* Insert before index; index equal to length appends. */
static int cp_vec_i32_insert(cp_vec_i32 *vec, size_t index, int32_t value)
{
    size_t old_length;
    if (!vec || index > vec->length) return 0;
    old_length = vec->length;
    if (!cp_vec_i32_push(vec, value)) return 0;
    memmove(vec->data + index + 1, vec->data + index,
            (old_length - index) * sizeof(*vec->data));
    vec->data[index] = value;
    return 1;
}

/* Remove and return an element, retaining the relative order of the rest. */
static int cp_vec_i32_remove(cp_vec_i32 *vec, size_t index, int32_t *out)
{
    if (!vec || !out || vec->length > vec->capacity || index >= vec->length || !vec->data) return 0;
    *out = vec->data[index];
    memmove(vec->data + index, vec->data + index + 1,
            (vec->length - index - 1) * sizeof(*vec->data));
    --vec->length;
    return 1;
}

static void cp_vec_i32_dispose(cp_vec_i32 *vec)
{
    if (!vec) return;
    free(vec->data);
    vec->data = NULL;
    vec->length = vec->capacity = 0;
}

typedef cp_vec_i32 VecI32;

impl cp_vec_i32 {
    static inline bool reserve_capacity(cp_vec_i32 *self, usize capacity) {
        return cp_vec_i32_reserve(self, capacity);
    }

    static inline bool append(cp_vec_i32 *self, i32 value) {
        return cp_vec_i32_push(self, value);
    }

    static inline bool at(const cp_vec_i32 *self, usize index, i32 *out) {
        return cp_vec_i32_get(self, index, out);
    }

    static inline bool pop_back(cp_vec_i32 *self, i32 *out) {
        return cp_vec_i32_pop(self, out);
    }

    static inline bool insert_at(cp_vec_i32 *self, usize index, i32 value) {
        return cp_vec_i32_insert(self, index, value);
    }

    static inline bool remove_at(cp_vec_i32 *self, usize index, i32 *out) {
        return cp_vec_i32_remove(self, index, out);
    }

    static inline void release(cp_vec_i32 *self) {
        cp_vec_i32_dispose(self);
    }
}
