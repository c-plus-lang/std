#include <time.h>

/* Seconds since the host epoch, or (time_t)-1 on failure. */
static time_t cp_time_now(void) { return time(NULL); }

/* Process CPU time in seconds, or -1.0 if the host cannot provide it. */
static double cp_time_cpu_seconds(void)
{
    clock_t value = clock();
    return value == (clock_t)-1 ? -1.0 : (double)value / CLOCKS_PER_SEC;
}

static inline time_t now(void) { return cp_time_now(); }
static inline f64 cpu_seconds(void) { return cp_time_cpu_seconds(); }
