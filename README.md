# Standard library (early development)

Build the standard library with `cd std && ../cppm/cppm build` (the repository
root `make` also does this). This produces `std/build/libcplus_std.a`. Importing
the C plus modules provides their definitions; the archive does not replace
those imports. Sources are under `std/src/`; the `cpc` launcher resolves the
`std` module namespace. Ordinary C code should use the host C library headers.

See `tests/std-example/` for a small `cppm` project using strings, vectors,
and I/O. Run it with `cd tests/std-example && ../../cppm/cppm run`.

Import modules with `#import <std.string>`, `<std.io>`, `<std.fs>`,
`<std.mem>`, `<std.math>`, `<std.os>`, `<std.time>`, `<std.vec>`, `<std.map>`,
or `<std.thread>`.

String views support `:find(needle)`, returning a logical index or -1, and
`:equals_ascii_case(other)` for locale-independent ASCII case folding. Both
accept strided views and embedded NUL bytes; an empty needle is found at zero.
`StringBuilder` holds caller-owned, fixed-capacity storage. Initialize it with
`{buffer, 0, capacity}`; `builder += view` or `builder:append(view)` returns
false if the data does not fit, without changing the builder. The source must
not overlap the storage. `:view()` borrows the written bytes; they are not
NUL-terminated. Do not use a view after its storage expires.

`std.net` supplies Linux/POSIX loopback listening, client sockets, timeouts,
and byte send/receive helpers. Socket descriptors are caller-owned and must be
closed. `std.http` supplies bounded response-header formatting for the HTTP
example; it is not a complete HTTP implementation.

`#import <std.io>` provides `io:print("text")` and `io:println("text")` for
NUL-terminated C strings. `print_string(view)` and `println_string(view)` write
`cp_string` views, including strided views and embedded NUL bytes. The `println`
variants append a newline. Each returns `bool` for write success; `print` and
`println` return false for a null pointer. These C plus helpers write to stdout;
`write_to(stream, view)` writes to another stream. `cp_io_write` remains
available from the module. Like normal buffered stdio, successful writes can still fail
when the stream is later flushed.

Each module also offers concise C plus names alongside the `cp_` functions:

| Module | C plus names |
| --- | --- |
| `std.string` | `String`, `string(cstr)`, `:equals`, `:slice`, `:slice_checked`, `:slice_copy` |
| `std.io` | `print`, `println`, `print_string`, `println_string`, `write_to` |
| `std.fs` | `open_read`, `open_write`, `close_file` |
| `std.mem` | `alloc`, `dealloc`, `copy_bytes`, `fill_bytes` |
| `std.math` | `sqrt`, `sin`, `cos` from C, and `abs_f64` |
| `std.os` | `env` |
| `std.time` | `now`, `cpu_seconds` |
| `std.vec` | `VecI32`, `:reserve_capacity`, `:append`, `:at`, `:pop_back`, `:insert_at`, `:remove_at`, `:release` |
| `std.map` | `MapI32I32`, `:insert`, `:lookup`, `:erase`, `:release` |
| `std.thread` | `Thread`, `ThreadFn`, `Mutex`, `:start`, `:join`, `:detach`, `:init`, `:lock`, `:unlock`, `:destroy` |

Both dotted and slash imports require qualified names. For unqualified names,
use a selective import such as `#import <std.io>:println`. C library APIs are
available through ordinary `#include`. Files returned by `open_read` and
`open_write` must be closed. `alloc` storage must be released with `dealloc`;
`copy_bytes` permits overlapping regions. `env` returns a borrowed pointer, and
`now` and `cpu_seconds` retain the C API's failure values. The vector and map
aliases are explicitly typed, not generic.

`std.thread` wraps POSIX threads and requires linking with `pthread`. Initialize
each `Thread` to zero before `:start(function, argument)`; the function has type
`void *(void *)`. Join or detach every successfully started thread. `:join`
accepts a `void **` result pointer or `NULL`; a successfully joined or detached
handle can be reused. A `Mutex` must be initialized before use and destroyed
after all users finish; do not copy an initialized mutex. Thread and mutex
operations return zero on success or a POSIX error number. Synchronize access
to shared data and do not concurrently manipulate the same thread handle.

`cp_string` is a non-owning, potentially strided byte span. Its backing storage must outlive it;
embedded NUL bytes are allowed when the span is constructed explicitly.
`cp_string_from_cstr` creates a borrowed span, and `cp_string_equal` compares
contents. In C plus, `==`, `!=`, and `:equals(...)` also compare contents.

`:slice(start, step, end)` returns a borrowed view without allocating; invalid
bounds produce an empty view. `:slice_checked(...)` and `cp_string_slice_view`
return a status and leave the output unchanged on failure. Views can be sliced
again, compared, and written with `cp_io_write` without flattening.

`cp_string_slice_into` and `:slice_copy(...)` copy to non-overlapping
caller-provided storage.
Indices describe a half-open interval. Steps may be positive or negative;
for a negative step, end `-1` includes index zero. Both return zero on invalid
bounds or insufficient output space and leave the output argument unchanged.

Other modules currently provide small wrappers, not complete APIs.
`std.vec` currently supplies `cp_vec_i32`, an explicitly typed integer vector;
initialize it to zero and call `cp_vec_i32_dispose` to release its storage.
Mutating operations can invalidate pointers into the vector. Generic vectors
are not yet implemented. Indexed insertion and removal preserve element order;
invalid indices and allocation failures leave the vector unchanged. Output
pointers passed to removal must not point into the vector's storage.
`std.map` similarly provides `cp_map_i32_i32`, a sorted integer map with
logarithmic lookup and linear insertion/removal. It must also be disposed.
