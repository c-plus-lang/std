#include <math.h>

static double cp_math_sqrt(double value) { return sqrt(value); }
static double cp_math_sin(double value) { return sin(value); }
static double cp_math_cos(double value) { return cos(value); }
static double cp_math_abs(double value) { return fabs(value); }

/* sqrt, sin, and cos are already provided by the C math header. */
static inline f64 abs_f64(f64 value) { return cp_math_abs(value); }
