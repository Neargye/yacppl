# Yet Another C++ Library

Small standalone C++ headers: scope guards that restore values, portable attributes, SFINAE helpers, byte utilities, and newer standard utilities for older language modes. Copy the header you need from `include/`: no header depends on another. Functions and types live in `nstd`.

| Header | Minimum | Use | Example |
| --- | --- | --- | --- |
| [state_saver.hpp](include/state_saver.hpp) | C++11 | Restore a value on scope exit, failure, or success | [Exit](example/state_saver_exit_example.cpp) / [Fail](example/state_saver_fail_example.cpp) / [Success](example/state_saver_success_example.cpp) |
| [attributes.hpp](include/attributes.hpp) | C++98 | Portable attributes, branch hints, and assumptions | [Attributes](example/attributes_example.cpp) |
| [unused.hpp](include/unused.hpp) | C++11 | Mark values as intentionally unused | [Unused](example/unused_example.cpp) |
| [concepts.hpp](include/concepts.hpp) | C++11 | Constrain overloads with SFINAE aliases such as `Integral<T>` | [Constraints](example/concepts_example.cpp) |
| [type_traits.hpp](include/type_traits.hpp) | C++11 | Detect valid expressions and transform types | [Type traits](example/type_traits_example.cpp) |
| [byte.hpp](include/byte.hpp) | C++17 | Work with bytes and copy object representations | [Byte operations](example/byte_example.cpp) |
| [utility.hpp](include/utility.hpp) | C++17 | Forward values, iterate at compile time, and compare signed and unsigned integers | [Utilities](example/utility_example.cpp) |

## state_saver

Saves a variable and puts its old value back when the scope ends, so a temporary change cannot leak through an early return or an exception.

```cpp
#include <state_saver.hpp>

void use_temporary_value(int& value) {
  SAVER_EXIT(value); // Restores value on return or exception.
  value = 42;
}
```

- `SAVER_EXIT(x)` always restores, `SAVER_FAIL(x)` only when an exception leaves the scope, `SAVER_SUCCESS(x)` only when none does.
- `MAKE_SAVER_EXIT(guard, x)` names the guard: `guard.restore()` restores now, `guard.dismiss()` cancels the restore. `WITH_SAVER_EXIT(x) { ... }` limits the guard to a block; use a named guard if the block needs `break` or `continue`. The `FAIL` and `SUCCESS` forms work the same way.
- `x` must be a mutable lvalue that outlives the guard (not a pointer or array), copyable, assignable, and nothrow destructible.
- Restore exceptions propagate by default; during stack unwinding this calls `std::terminate`. Define `STATE_SAVER_NO_THROW_RESTORE` to require `noexcept` assignment, or `STATE_SAVER_SUPPRESS_THROW_RESTORE` to swallow restore exceptions (optionally handled by a non-throwing `STATE_SAVER_CATCH_HANDLER`). Use the same settings in every translation unit.
- Clang 22 with `-pedantic` warns about `__COUNTER__` when an unnamed guard is written inside another macro's arguments. Use a named guard there.

## attributes

Macros that expand to the best spelling for the current compiler and language mode, or to nothing: `ATTR_NODISCARD`, `ATTR_NODISCARD_MSG(msg)`, `ATTR_MAYBE_UNUSED`, `ATTR_DEPRECATED(msg)`, `ATTR_NORETURN`, `ATTR_ALWAYS_INLINE`, `ATTR_FALLTHROUGH`, `ATTR_LIKELY(x)`, `ATTR_UNLIKELY(x)`, `ATTR_ASSUME(x)`, `ATTR_NO_UNIQUE_ADDRESS`, `ATTR_TRIVIAL_ABI`. Define one before including the header to override it.

```cpp
ATTR_NODISCARD int parse(const char* text);

if (ATTR_UNLIKELY(error)) {
  return;
}

switch (kind) {
  case 1:
    prepare();
    ATTR_FALLTHROUGH;
  case 2:
    run();
}
```

- Place `ATTR_NODISCARD` before a function declaration. In C++11 and later it can also follow `struct` or `class` when the compiler supports it on types.
- Use `ATTR_ASSUME(expr)` as a statement, with a condition that always holds and has no side effects.
- `ATTR_NO_UNIQUE_ADDRESS` changes layout and `ATTR_TRIVIAL_ABI` changes the calling convention. Compile shared types with the same settings everywhere.

## unused

`NSTD_UNUSED(a, b)` silences unused warnings without evaluating its arguments. `nstd::unused(a, b)` is an ordinary call that evaluates them.

## concepts

SFINAE aliases that name `T` when the condition holds and remove the overload otherwise:

```cpp
template <typename T>
nstd::FloatingPoint<T> half(T value) { // Only for floating-point T.
  return value / 2;
}

template <typename T, typename = nstd::Object<T>>
void reset(T& object) {
  object = T{};
}
```

## type_traits

C++14/17 aliases and traits for C++11 (`enable_if_t`, `void_t`, `conjunction`, `remove_cvref_t`, `type_identity_t`, `is_nothrow_convertible`, ...), the detection idiom (`is_detected`, `detected_t`, `detected_or_t`), and helpers such as `remove_all_ptr_t` and `is_same_signedness`.

```cpp
template <typename T>
using size_member_t = decltype(std::declval<const T&>().size());

static_assert(nstd::is_detected<size_member_t, std::string>::value, "");
static_assert(!nstd::is_detected<size_member_t, int>::value, "");
```

## byte

`nstd::byte` with bitwise operators, plus `to_bytes` and `from_bytes` to copy object representations.

```cpp
std::array<nstd::byte, sizeof(header)> buffer{};
nstd::to_bytes(buffer, header); // Does not compile if buffer is too small.
const auto copy = nstd::from_bytes<packet_header>(buffer);
```

- `nstd::to_byte(i)` requires `0 <= i <= 255` (the `unsigned char` range). Shift counts must be nonnegative and less than `std::numeric_limits<unsigned int>::digits`. Both preconditions are checked when assertions are enabled.
- A buffer is a pointer, C array, or `std::array` of `nstd::byte`, `std::byte`, `unsigned char`, or `char`. Array sizes are checked: copying an object that does not fit does not compile, and a counted copy that does not fit asserts and copies nothing. Pointers are not checked.
- `nstd::to_bytes(dst, p)` copies the pointer itself; `nstd::to_bytes(dst, p, count)` copies `count` objects that `p` points to. `nstd::from_bytes` follows the same rule.
- Copy only trivially copyable objects, and only bytes that form a valid value of the destination type, such as bytes written by `to_bytes` for the same type. This is not a serialization format. Do not copy base-class or `[[no_unique_address]]` subobjects.

## utility

Safe signed/unsigned comparison (`cmp_less`, `cmp_equal`, ..., `in_range`), `to_underlying`, `forward_like`, `bit_cast`, `invoke_each` and `apply_each` (call a function for each argument or tuple element), `constexpr_for`, `unforward`, `decay_copy`, and a `move` that rejects const objects.

```cpp
nstd::cmp_less(-1, 0u);            // true, while -1 < 0u is false.
nstd::in_range<std::uint8_t>(300); // false.

nstd::invoke_each([](const auto& x) { std::cout << x << '\n'; }, 1, "two", 3.0);

const auto values = std::make_tuple(1, "two", 3.0);
nstd::constexpr_for<0, std::tuple_size_v<decltype(values)>>([&](auto i) { std::cout << std::get<i>(values) << '\n'; });
```

- `nstd::bit_cast<To>(from)` copies between same-size trivially copyable types. The source must be non-volatile and the destination must be cv-unqualified, default-constructible, and trivially constructible from either a const lvalue or an rvalue of its own type. The bytes must represent a valid destination value. This helper is not `constexpr`.
- `nstd::constexpr_for<Start, End, Inc = 1>(f)` calls `f` with an `std::integral_constant` for each index from `Start` below `End`. The values may have different integer types (not `bool`): they are converted to their common type, which is also the index type, and must be representable in it. `Inc` must be positive.
- `nstd::unforward(x)` returns a copy (or move) of `x` without cv and reference qualifiers. `nstd::decay_copy(x)` also decays arrays and functions to pointers, as passing by value does.

[MIT License](LICENSE)
