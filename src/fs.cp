#include <stdio.h>

/* FILE ownership transfers to the caller, who must close it. */
static FILE *cp_fs_open_read(const char *path)
{
    return path ? fopen(path, "rb") : NULL;
}
static FILE *cp_fs_open_write(const char *path)
{
    return path ? fopen(path, "wb") : NULL;
}
static int cp_fs_close(FILE *file)
{
    return file && fclose(file) == 0;
}

static inline FILE *open_read(const char *path) { return cp_fs_open_read(path); }
static inline FILE *open_write(const char *path) { return cp_fs_open_write(path); }
static inline bool close_file(FILE *file) { return cp_fs_close(file); }
