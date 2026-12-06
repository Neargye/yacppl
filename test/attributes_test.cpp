// Licensed under the MIT License <http://opensource.org/licenses/MIT>.
// SPDX-License-Identifier: MIT
// Copyright (c) 2018 - 2026 Daniil Goncharov <neargye@gmail.com>.

#include <attributes.hpp>

int fallthrough_value(int value) {
  int result = 0;
  switch (value) {
    case 1:
      result += 1;
      ATTR_FALLTHROUGH;
    case 2:
      result += 2;
      break;
    default:
      break;
  }
  return result;
}

// An unused internal-linkage function: MSVC before C++17 reports C4505 unless the macro suppresses it.
ATTR_MAYBE_UNUSED static int unused_function() {
  return 0;
}

#if !defined(_MSC_VER) && __cplusplus < 201103L
int main() {
  return (fallthrough_value(1) == 3 && fallthrough_value(2) == 2 && fallthrough_value(0) == 0) ? 0 : 1;
}
#else

ATTR_NODISCARD int nodiscard_value() {
  return 42;
}

ATTR_NODISCARD_MSG("use the computed value") int nodiscard_msg_value() {
  return 43;
}

struct ATTR_NODISCARD nodiscard_type {
  int value;
};

nodiscard_type make_nodiscard_type() {
  return nodiscard_type{44};
}

#if defined(TEST_NODISCARD_CASE)
void check_nodiscard() {
#if TEST_NODISCARD_CASE == 1
  nodiscard_value();
#elif TEST_NODISCARD_CASE == 2
  nodiscard_msg_value();
#elif TEST_NODISCARD_CASE == 3
  make_nodiscard_type();
#else
  static_cast<void>(nodiscard_value());
  static_cast<void>(nodiscard_msg_value());
  static_cast<void>(make_nodiscard_type());
#endif
}
#else

#include <doctest.h>

#include <stdexcept>
#include <type_traits>

struct empty_type {};

struct holder {
  ATTR_NO_UNIQUE_ADDRESS empty_type empty;
  int value = 0;
};

ATTR_MAYBE_UNUSED static int unused_value = 0;

ATTR_NORETURN void throw_now() {
  throw std::runtime_error{"done"};
}

ATTR_ALWAYS_INLINE int inline_value(int value) {
  return value + 1;
}

ATTR_DEPRECATED("use nodiscard_value instead") int deprecated_value() {
  return 1;
}

struct ATTR_TRIVIAL_ABI trivial_abi_type {
  int value = 0;
};

struct branch_condition {
  bool value;
  int& conversions;
  int& negations;

  explicit operator bool() const noexcept {
    ++conversions;
    return value;
  }

  bool operator!() const noexcept {
    ++negations;
    return value;
  }
};

struct condition_without_negation {
  explicit operator bool() const noexcept { return true; }
  bool operator!() const = delete;
};

TEST_CASE("branch hints preserve boolean conversion and evaluate once") {
  int conversions = 0;
  int negations = 0;
  branch_condition condition{true, conversions, negations};

  static_assert(std::is_same<decltype(ATTR_LIKELY(condition)), bool>::value, "ATTR_LIKELY must yield bool on every compiler.");
  static_assert(std::is_same<decltype(ATTR_UNLIKELY(condition)), bool>::value, "ATTR_UNLIKELY must yield bool on every compiler.");

  CHECK(ATTR_LIKELY(condition));
  CHECK(ATTR_UNLIKELY(condition));
  condition.value = false;
  CHECK_FALSE(ATTR_LIKELY(condition));
  CHECK_FALSE(ATTR_UNLIKELY(condition));
  CHECK(conversions == 4);
  CHECK(negations == 0);

  CHECK(ATTR_LIKELY(condition_without_negation{}));
  CHECK(ATTR_UNLIKELY(condition_without_negation{}));

  int evaluations = 0;
  CHECK(ATTR_LIKELY(++evaluations));
  CHECK(evaluations == 1);
  CHECK(ATTR_UNLIKELY(++evaluations));
  CHECK(evaluations == 2);
}

TEST_CASE("attributes macros compile and preserve runtime behavior") {
  holder h{};
  trivial_abi_type trivial_abi{};
  h.value = nodiscard_value();

  ATTR_ASSUME(h.value == 42);

  CHECK(h.value == 42);
  CHECK(inline_value(41) == 42);
  CHECK(nodiscard_msg_value() == 43);
  CHECK(trivial_abi.value == 0);
  CHECK(fallthrough_value(1) == 3);
  CHECK(fallthrough_value(2) == 2);
  CHECK(fallthrough_value(0) == 0);
  CHECK(ATTR_LIKELY(h.value == 42));
  CHECK_FALSE(ATTR_UNLIKELY(h.value != 42));
  CHECK_THROWS_AS(throw_now(), const std::runtime_error&);
}

TEST_CASE("nodiscard results can be discarded explicitly") {
  static_cast<void>(nodiscard_value());
  static_cast<void>(nodiscard_msg_value());
  static_cast<void>(make_nodiscard_type());

  CHECK(make_nodiscard_type().value == 44);
}

#endif // TEST_NODISCARD_CASE
#endif // C++11 and later
