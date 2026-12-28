#import <std.string>:(cp_string, cp_string_from_cstr)
#include <stdio.h>

/* Returns nonzero only when every byte was written. */
static int cp_io_write(FILE *stream, cp_string text)
{
    const char *p = text.data;
    ptrdiff_t stride = text.stride ? text.stride : 1;
    size_t i;
    if (!stream || (text.length && !text.data)) return 0;
    if (!text.length) return 1;
    if (stride == 1) return fwrite(text.data, 1, text.length, stream) == text.length;
    for (i = 0; i < text.length; ++i) {
        if (fwrite(p, 1, 1, stream) != 1) return 0;
        if (i + 1 < text.length) p += stride;
    }
    return 1;
}

/* These C plus helpers write to stdout or a caller-supplied stream. */
static inline bool write_to(FILE *stream, cp_string text) {
    return cp_io_write(stream, text);
}

static inline bool print_string(cp_string text) {
    return write_to(stdout, text);
}

static inline bool println_string(cp_string text) {
    return print_string(text) && fputc('\n', stdout) != EOF;
}

static inline void error(const char *message) { fprintf(stderr, "%s\n", message); }
static inline void error_system(const char *message) { perror(message); }
static inline void print_unsigned(unsigned int value) { printf("%u", value); }
static inline void flush(void) { fflush(stdout); }

static inline bool print(const char *text) {
    return text && print_string(cp_string_from_cstr(text));
}

static inline bool println(const char *text) {
    return text && println_string(cp_string_from_cstr(text));
}
