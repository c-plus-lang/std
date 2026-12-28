#include <stdlib.h>

/* The returned environment string is borrowed from the host environment. */
static const char *cp_os_getenv(const char *name)
{
    return name ? getenv(name) : NULL;
}

/* The returned string is borrowed from the host environment. */
static inline const char *env(const char *name) { return cp_os_getenv(name); }

static inline bool parse_port(const char *text, int *port) {
    char *end;
    long value;
    if (!text || !*text || !port) return false;
    value = strtol(text, &end, 10);
    if (*end || value < 0 || value > 65535) return false;
    *port = (int)value;
    return true;
}
