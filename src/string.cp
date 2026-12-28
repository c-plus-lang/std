#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* A non-owning byte string; the caller owns the underlying storage. */
typedef struct cp_string {
    const char *data;
    size_t length;
    ptrdiff_t stride; /* zero is treated as one for old C initializers */
} cp_string;

static cp_string cp_string_from_cstr(const char *s)
{
    cp_string result;
    result.data = s;
    result.length = s ? strlen(s) : 0;
    result.stride = 1;
    return result;
}

static int cp_string_equal(cp_string a, cp_string b)
{
    size_t i;
    const char *ap = a.data, *bp = b.data;
    ptrdiff_t as = a.stride ? a.stride : 1;
    ptrdiff_t bs = b.stride ? b.stride : 1;
    if (a.length != b.length) return 0;
    if (!a.length) return 1;
    if (!ap || !bp) return 0;
    if (as == 1 && bs == 1) return !memcmp(ap, bp, a.length);
    for (i = 0; i < a.length; ++i) {
        if (*ap != *bp) return 0;
        if (i + 1 < a.length) { ap += as; bp += bs; }
    }
    return 1;
}

/* ASCII-only folding is appropriate for protocol field names, independent of locale. */
static int cp_string_equal_ascii_case_impl(cp_string a, cp_string b)
{
    size_t i;
    ptrdiff_t as = a.stride ? a.stride : 1, bs = b.stride ? b.stride : 1;
    const char *ap = a.data, *bp = b.data;
    if (a.length != b.length || (a.length && (!ap || !bp))) return 0;
    for (i = 0; i < a.length; ++i) {
        unsigned char x = (unsigned char)*ap, y = (unsigned char)*bp;
        if (x >= 'A' && x <= 'Z') x += 'a' - 'A';
        if (y >= 'A' && y <= 'Z') y += 'a' - 'A';
        if (x != y) return 0;
        if (i + 1 < a.length) { ap += as; bp += bs; }
    }
    return 1;
}

/* Return a logical index, or -1 when not found. Supports strided views. */
static ptrdiff_t cp_string_find_impl(cp_string haystack, cp_string needle)
{
    size_t i, j;
    ptrdiff_t hs = haystack.stride ? haystack.stride : 1;
    ptrdiff_t ns = needle.stride ? needle.stride : 1;
    const char *start = haystack.data;
    if ((haystack.length && !start) || (needle.length && !needle.data) ||
        haystack.length > PTRDIFF_MAX || needle.length > haystack.length) return -1;
    if (!needle.length) return 0;
    for (i = 0; i <= haystack.length - needle.length; ++i) {
        const char *h = start, *n = needle.data;
        for (j = 0; j < needle.length && *h == *n; ++j) {
            if (j + 1 < needle.length) { h += hs; n += ns; }
        }
        if (j == needle.length) return (ptrdiff_t)i;
        if (i < haystack.length - needle.length) start += hs;
    }
    return -1;
}

static int cp_string_checked_mul(ptrdiff_t a, ptrdiff_t b, ptrdiff_t *out)
{
    size_t x = a < 0 ? (size_t)0 - (size_t)a : (size_t)a;
    size_t y = b < 0 ? (size_t)0 - (size_t)b : (size_t)b;
    int negative = (a < 0) != (b < 0);
    size_t limit = (size_t)PTRDIFF_MAX + (size_t)negative;
    size_t product;
    if (y && x > limit / y) return 0;
    product = x * y;
    if (negative && product == (size_t)PTRDIFF_MAX + 1)
        *out = PTRDIFF_MIN;
    else
        *out = negative ? -(ptrdiff_t)product : (ptrdiff_t)product;
    return 1;
}

/* Borrow a stepped half-open range; end -1 is allowed for reverse slices. */
static int cp_string_slice_view(cp_string s, ptrdiff_t start, ptrdiff_t step,
                                ptrdiff_t end, cp_string *out)
{
    size_t count, distance, step_size;
    ptrdiff_t source_stride = s.stride ? s.stride : 1;
    ptrdiff_t offset, result_stride, extent;
    cp_string result;
    if (!out || !step || s.length > PTRDIFF_MAX || (s.length && !s.data))
        return 0;
    if (step > 0) {
        if (start < 0 || end < start || (size_t)end > s.length) return 0;
        distance = (size_t)end - (size_t)start;
        step_size = (size_t)step;
    } else {
        if (end < -1 || start < end || start >= (ptrdiff_t)s.length) return 0;
        distance = (size_t)start - (size_t)end;
        step_size = (size_t)0 - (size_t)step;
    }
    count = distance / step_size + (distance % step_size != 0);
    if (!count) {
        result.data = NULL;
        result.length = 0;
        result.stride = 1;
        *out = result;
        return 1;
    }
    if (!cp_string_checked_mul(start, source_stride, &offset) ||
        !cp_string_checked_mul(step, source_stride, &result_stride) ||
        !cp_string_checked_mul((ptrdiff_t)(count - 1), result_stride, &extent))
        return 0;
    result.data = s.data + offset;
    result.length = count;
    result.stride = result_stride;
    *out = result;
    return 1;
}

/* Copy a half-open range to non-overlapping caller-owned storage. */
static int cp_string_slice_into(cp_string s, ptrdiff_t start, ptrdiff_t step,
                                ptrdiff_t end, char *buffer, size_t capacity,
                                cp_string *out)
{
    cp_string view, result;
    size_t i;
    const char *p;
    if (!out || !cp_string_slice_view(s, start, step, end, &view) ||
        view.length > capacity || (view.length && !buffer))
        return 0;
    p = view.data;
    for (i = 0; i < view.length; ++i) {
        buffer[i] = *p;
        if (i + 1 < view.length) p += view.stride;
    }
    result.data = buffer;
    result.length = view.length;
    result.stride = 1;
    *out = result;
    return 1;
}

typedef cp_string String;

static inline String string(const char *text) { return cp_string_from_cstr(text); }

/* Fixed-capacity builder; storage belongs to the caller and is not NUL-terminated. */
struct StringBuilder {
    char *data;
    usize length;
    usize capacity;
};

impl StringBuilder {
    /* Source must not overlap the builder's storage. Failure leaves it unchanged. */
    static inline bool append(StringBuilder *self, cp_string text) {
        usize i;
        const char *p = text.data;
        isize stride = text.stride ? text.stride : 1;
        if (!self || self->length > self->capacity ||
            text.length > self->capacity - self->length ||
            (text.length && (!p || !self->data))) return false;
        for (i = 0; i < text.length; ++i) {
            self->data[self->length + i] = *p;
            if (i + 1 < text.length) p += stride;
        }
        self->length += text.length;
        return true;
    }

    static inline bool operator+=(StringBuilder *self, cp_string text) {
        return self:append(text);
    }

    static inline cp_string view(StringBuilder *self) {
        cp_string result = { NULL, 0, 1 };
        if (self && self->length <= self->capacity) {
            result.data = self->data;
            result.length = self->length;
        }
        return result;
    }
}

impl cp_string {
    static inline bool operator==(cp_string self, cp_string other) {
        return cp_string_equal(self, other);
    }

    static inline bool operator!=(cp_string self, cp_string other) {
        return !cp_string_equal(self, other);
    }

    static inline bool equals(cp_string self, cp_string other) {
        return cp_string_equal(self, other);
    }

    static inline bool equals_ascii_case(cp_string self, cp_string other) {
        return cp_string_equal_ascii_case_impl(self, other);
    }

    static inline isize find(cp_string self, cp_string needle) {
        return cp_string_find_impl(self, needle);
    }

    /* Invalid bounds produce an empty view; use slice_checked to distinguish. */
    static inline cp_string slice(cp_string self, isize start, isize step, isize end) {
        cp_string result = { NULL, 0, 1 };
        cp_string_slice_view(self, start, step, end, &result);
        return result;
    }

    static inline bool slice_checked(cp_string self, isize start, isize step,
                                     isize end, cp_string *out) {
        return cp_string_slice_view(self, start, step, end, out);
    }

    /* The output buffer remains owned by the caller. */
    static inline bool slice_copy(cp_string self, isize start, isize step,
                                  isize end, char *buffer, usize capacity,
                                  cp_string *out) {
        return cp_string_slice_into(self, start, step, end, buffer, capacity, out);
    }
}
