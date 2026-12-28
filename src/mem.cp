#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static void *cp_mem_alloc(size_t size) { return malloc(size); }
static void cp_mem_free(void *ptr) { free(ptr); }
static void *cp_mem_copy(void *dst, const void *src, size_t size)
{
    return memmove(dst, src, size);
}
static void *cp_mem_set(void *dst, int byte, size_t size)
{
    return memset(dst, byte, size);
}

static inline void *alloc(usize size) { return cp_mem_alloc(size); }
static inline void dealloc(void *ptr) { cp_mem_free(ptr); }
static inline void *copy_bytes(void *dst, const void *src, usize size) {
    return cp_mem_copy(dst, src, size);
}
static inline void *fill_bytes(void *dst, int byte, usize size) {
    return cp_mem_set(dst, byte, size);
}
