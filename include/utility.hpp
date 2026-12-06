//  _   _  _____ _______ _____     _____
// | \ | |/ ____|__   __|  __ \   / ____|_     _
// |  \| | (___    | |  | |  | | | |   _| |_ _| |_
// | . ` |\___ \   | |  | |  | | | |  |_   _|_   _|
// | |\  |____) |  | |  | |__| | | |____|_|   |_|
// |_| \_|_____/   |_|  |_____/   \_____|
//
// Licensed under the MIT License <http://opensource.org/licenses/MIT>.
// SPDX-License-Identifier: MIT
// Copyright (c) 2018 - 2026 Daniil Goncharov <neargye@gmail.com>.
//
// Permission is hereby  granted, free of charge, to any  person obtaining a copy
// of this software and associated  documentation files (the "Software"), to deal
// in the Software  without restriction, including without  limitation the rights
// to  use, copy,  modify, merge,  publish, distribute,  sublicense, and/or  sell
// copies  of  the Software,  and  to  permit persons  to  whom  the Software  is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE  IS PROVIDED "AS  IS", WITHOUT WARRANTY  OF ANY KIND,  EXPRESS OR
// IMPLIED,  INCLUDING BUT  NOT  LIMITED TO  THE  WARRANTIES OF  MERCHANTABILITY,
// FITNESS FOR  A PARTICULAR PURPOSE AND  NONINFRINGEMENT. IN NO EVENT  SHALL THE
// AUTHORS  OR COPYRIGHT  HOLDERS  BE  LIABLE FOR  ANY  CLAIM,  DAMAGES OR  OTHER
// LIABILITY, WHETHER IN AN ACTION OF  CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE  OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#ifndef NEARGYE_NSTD_UTILITY_HPP
#define NEARGYE_NSTD_UTILITY_HPP

#include <cstring>
#include <functional>
#include <initializer_list>
#include <limits>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

namespace nstd {

namespace detail {

template <bool...>
struct bool_pack {};

// Pack expansions instead of fold expressions keep large packs below compiler nesting limits (256 operands on Clang 16-20).
template <bool... B>
inline constexpr bool all_of_v = std::is_same_v<bool_pack<true, B...>, bool_pack<B..., true>>;

// Discarding a prvalue result materializes it: the type must be complete, concrete and destructible.
template <typename R, typename = void>
struct is_discardable_result : std::bool_constant<std::is_void_v<R> || std::is_reference_v<R>> {};

template <typename R>
struct is_discardable_result<R, std::void_t<decltype(sizeof(R))>> : std::bool_constant<!std::is_abstract_v<R> && std::is_destructible_v<R>> {};

template <typename F, typename Arg, typename = void>
struct is_discardable_invocation : std::false_type {};

template <typename F, typename Arg>
struct is_discardable_invocation<F, Arg, std::enable_if_t<std::is_invocable_v<F&, Arg>>> : is_discardable_result<std::invoke_result_t<F&, Arg>> {};

// The nothrow query names the result's destructor, so it is instantiated only for valid calls.
template <typename F, typename Arg>
struct is_nothrow_discardable_invocation : std::conjunction<is_discardable_invocation<F, Arg>, std::is_nothrow_invocable<F&, Arg>> {};

template <typename F, typename... Args>
using enable_if_invocable_each_t = std::enable_if_t<all_of_v<is_discardable_invocation<F, Args>::value...>>;

template <typename F, typename... Args>
inline constexpr bool is_nothrow_invocable_each_v = all_of_v<is_nothrow_discardable_invocation<F, Args>::value...>;

// ADL also finds get overloads declared after this header, such as ranges::get.
using std::get;

template <typename F, typename Tuple, std::size_t... I>
auto test_applicable_each(std::index_sequence<I...>) -> std::bool_constant<all_of_v<is_discardable_invocation<F, decltype(get<I>(std::declval<Tuple>()))>::value...>>;

template <typename, typename>
auto test_applicable_each(...) -> std::false_type;

template <typename F, typename Tuple, std::size_t... I>
auto test_nothrow_applicable_each(std::index_sequence<I...>) -> std::bool_constant<all_of_v<(noexcept(get<I>(std::declval<Tuple>())) && is_nothrow_discardable_invocation<F, decltype(get<I>(std::declval<Tuple>()))>::value)...>>;

template <typename, typename>
auto test_nothrow_applicable_each(...) -> std::false_type;

template <typename F, typename Tuple, typename = void>
struct apply_each_traits {
  static constexpr bool is_applicable = false;
  static constexpr bool is_nothrow = false;
};

template <typename F, typename Tuple>
struct apply_each_traits<F, Tuple, std::void_t<decltype(std::tuple_size<std::remove_reference_t<Tuple>>::value)>> {
  using indices = std::make_index_sequence<std::tuple_size<std::remove_reference_t<Tuple>>::value>;

  static constexpr bool is_applicable = decltype(test_applicable_each<F, Tuple>(indices{}))::value;
  static constexpr bool is_nothrow = decltype(test_nothrow_applicable_each<F, Tuple>(indices{}))::value;
};

template <typename F, typename Tuple, std::size_t... I>
constexpr void apply_each_impl(F&& f, Tuple&& t, std::index_sequence<I...>) {
  // A temporary list keeps callback results alive through the last call on MSVC as well.
  static_cast<void>(std::initializer_list<bool>{(static_cast<void>(std::invoke(f, get<I>(std::forward<Tuple>(t)))), true)...});
}

template <typename From, typename To>
using copy_const_t = std::conditional_t<std::is_const_v<From>, std::add_const_t<To>, To>;

template <typename T, typename U>
using forward_like_t = std::conditional_t<std::is_lvalue_reference_v<T&&>,
                                          copy_const_t<std::remove_reference_t<T>, std::remove_reference_t<U>>&,
                                          copy_const_t<std::remove_reference_t<T>, std::remove_reference_t<U>>&&>;

template <typename T>
using enable_if_mutable_t = std::enable_if_t<!std::is_const_v<std::remove_reference_t<T>>, int>;

template <typename T>
using enable_if_referenceable_t = std::enable_if_t<std::is_reference_v<std::add_lvalue_reference_t<T>>, int>;

template <typename T>
inline constexpr bool is_standard_integer_v = std::is_integral_v<T> &&
    !std::is_same_v<std::remove_cv_t<T>, bool> &&
    !std::is_same_v<std::remove_cv_t<T>, char> &&
    !std::is_same_v<std::remove_cv_t<T>, wchar_t> &&
    !std::is_same_v<std::remove_cv_t<T>, char16_t> &&
    !std::is_same_v<std::remove_cv_t<T>, char32_t>
#if defined(__cpp_char8_t)
    && !std::is_same_v<std::remove_cv_t<T>, char8_t>
#endif
    ;

template <typename T>
using require_standard_integer_t = std::enable_if_t<is_standard_integer_v<T>, int>;

template <typename T, typename U>
using require_standard_integer_pair_t = std::enable_if_t<is_standard_integer_v<T> && is_standard_integer_v<U>, int>;

template <typename T>
inline constexpr bool is_constexpr_for_index_v = std::is_integral_v<T> && !std::is_same_v<T, bool>;

// Only a negative value can fail to convert to the common index type.
template <typename Index, auto V, bool = std::is_signed_v<decltype(V)> && std::is_unsigned_v<Index>>
struct is_representable_index : std::true_type {};

template <typename Index, auto V>
struct is_representable_index<Index, V, true> : std::bool_constant<(V >= 0)> {};

template <auto Start, auto End, auto Inc,
          bool = is_constexpr_for_index_v<decltype(Start)> && is_constexpr_for_index_v<decltype(End)> && is_constexpr_for_index_v<decltype(Inc)>>
struct constexpr_for_range {
  static constexpr bool is_valid = false;
};

template <auto Start, auto End, auto Inc>
struct constexpr_for_range<Start, End, Inc, true> {
  using index_type = std::common_type_t<decltype(Start), decltype(End), decltype(Inc)>;
  static constexpr index_type start = static_cast<index_type>(Start);
  static constexpr index_type end = static_cast<index_type>(End);
  static constexpr index_type inc = static_cast<index_type>(Inc);
  static constexpr bool is_valid = Inc > 0 && is_representable_index<index_type, Start>::value && is_representable_index<index_type, End>::value;
};

// Computed in the unsigned type so that no intermediate value overflows.
template <auto Start, auto End, auto Inc, typename U = std::make_unsigned_t<decltype(Start)>>
constexpr U constexpr_for_count() noexcept {
  if constexpr (Start < End) {
    const auto distance = static_cast<U>(static_cast<U>(End) - static_cast<U>(Start));
    return static_cast<U>(static_cast<U>(distance - 1U) / static_cast<U>(Inc) + 1U);
  } else {
    return 0;
  }
}

template <auto Start, auto Inc, typename U, U I>
using constexpr_for_index_t = std::integral_constant<decltype(Start), static_cast<decltype(Start)>(static_cast<U>(static_cast<U>(Start) + static_cast<U>(I * static_cast<U>(Inc))))>;

template <auto Start, auto End, auto Inc>
using constexpr_for_indices_t = std::make_integer_sequence<std::make_unsigned_t<decltype(Start)>, constexpr_for_count<Start, End, Inc>()>;

template <typename F, typename I, typename = void>
struct is_constexpr_for_callable : std::false_type {};

template <typename F, typename I>
struct is_constexpr_for_callable<F, I, std::void_t<decltype(std::declval<F&>()(I{}))>> : is_discardable_result<decltype(std::declval<F&>()(I{}))> {};

template <auto Start, auto Inc, typename F, typename Indices>
struct is_constexpr_for_invocable;

template <auto Start, auto Inc, typename F, typename U, U... I>
struct is_constexpr_for_invocable<Start, Inc, F, std::integer_sequence<U, I...>>
    : std::bool_constant<all_of_v<is_constexpr_for_callable<F, constexpr_for_index_t<Start, Inc, U, I>>::value...>> {};

template <typename F, typename Range, bool = Range::is_valid>
struct constexpr_for_traits : std::false_type {};

template <typename F, typename Range>
struct constexpr_for_traits<F, Range, true> : is_constexpr_for_invocable<Range::start, Range::inc, F, constexpr_for_indices_t<Range::start, Range::end, Range::inc>> {};

// A separate call per index ends each callback result's lifetime before the next call.
template <typename I, typename F>
constexpr void constexpr_for_call(F& f) {
  static_cast<void>(f(I{}));
}

template <auto Start, auto Inc, typename F, typename U, U... I>
constexpr void constexpr_for_impl(F& f, std::integer_sequence<U, I...>) {
  const bool invoked[] = {true, (::nstd::detail::constexpr_for_call<constexpr_for_index_t<Start, Inc, U, I>>(f), true)...};
  static_cast<void>(invoked);
}

template <typename T>
using bit_cast_return_source_t = std::conditional_t<std::is_trivially_copy_constructible_v<T>, const T&, T&&>;

template <typename To, typename From>
using enable_if_bit_cast_t = std::enable_if_t<sizeof(To) == sizeof(From) && std::is_trivially_copyable_v<From> && std::is_trivially_copyable_v<To> &&
                                              !std::is_volatile_v<From> && !std::is_const_v<To> && !std::is_volatile_v<To> &&
                                              std::is_default_constructible_v<To> && std::is_trivially_constructible_v<To, bit_cast_return_source_t<To>>, To>;

} // namespace nstd::detail

template <typename T, detail::enable_if_mutable_t<T> = 0>
[[nodiscard]] constexpr auto move(T&& x) noexcept -> std::remove_reference_t<T>&& {
  return static_cast<std::remove_reference_t<T>&&>(x);
}

template <typename T, detail::enable_if_mutable_t<T> = 0>
[[nodiscard]] constexpr auto move_if_noexcept(T& x) noexcept -> std::conditional_t<!std::is_nothrow_move_constructible_v<T> && std::is_copy_constructible_v<T>, const T&, T&&> {
  return ::nstd::move(x);
}

template <typename T, detail::enable_if_mutable_t<T> = 0>
[[nodiscard]] constexpr auto move_assign_if_noexcept(T& x) noexcept -> std::conditional_t<!std::is_nothrow_move_assignable_v<T> && std::is_copy_assignable_v<T>, const T&, T&&> {
  return ::nstd::move(x);
}

template <typename T>
[[nodiscard]] constexpr auto forward(std::remove_reference_t<T>& t) noexcept -> T&& {
  return static_cast<T&&>(t);
}

template <typename T, std::enable_if_t<!std::is_lvalue_reference_v<T>, int> = 0>
[[nodiscard]] constexpr auto forward(std::remove_reference_t<T>&& t) noexcept -> T&& {
  return static_cast<T&&>(t);
}

// Copies or moves into a prvalue of the same type without cv and reference; arrays and functions are rejected.
template <typename T, std::enable_if_t<std::is_constructible_v<std::remove_cv_t<std::remove_reference_t<T>>, T&&>, int> = 0>
[[nodiscard]] constexpr auto unforward(T&& t) noexcept(std::is_nothrow_constructible_v<std::remove_cv_t<std::remove_reference_t<T>>, T&&>) -> std::remove_cv_t<std::remove_reference_t<T>> {
  return std::remove_cv_t<std::remove_reference_t<T>>(::nstd::forward<T>(t));
}

// Like unforward, but decays arrays and functions to pointers, as passing by value does.
template <typename T, std::enable_if_t<std::is_constructible_v<std::decay_t<T>, T&&>, int> = 0>
[[nodiscard]] constexpr auto decay_copy(T&& t) noexcept(std::is_nothrow_constructible_v<std::decay_t<T>, T&&>) -> std::decay_t<T> {
  return std::decay_t<T>(::nstd::forward<T>(t));
}

template <typename To, typename From>
[[nodiscard]] auto bit_cast(const From& src) noexcept(std::is_nothrow_default_constructible_v<To> && std::is_nothrow_constructible_v<To, detail::bit_cast_return_source_t<To>>) -> detail::enable_if_bit_cast_t<To, From> {
  To dst;
  static_cast<void>(std::memcpy(static_cast<void*>(std::addressof(dst)), std::addressof(src), sizeof(To)));
  return To(static_cast<detail::bit_cast_return_source_t<To>>(dst));
}

template <typename F, typename... Args>
constexpr auto invoke_each(F&& f, Args&&... args) noexcept(detail::is_nothrow_invocable_each_v<F, Args&&...>) -> detail::enable_if_invocable_each_t<F, Args&&...> {
  static_cast<void>(std::initializer_list<bool>{(static_cast<void>(std::invoke(f, std::forward<Args>(args))), true)...});
}

template <typename F, typename Tuple>
constexpr auto apply_each(F&& f, Tuple&& t) noexcept(detail::apply_each_traits<F, Tuple&&>::is_nothrow) -> std::enable_if_t<detail::apply_each_traits<F, Tuple&&>::is_applicable> {
  detail::apply_each_impl(std::forward<F>(f), std::forward<Tuple>(t), typename detail::apply_each_traits<F, Tuple&&>::indices{});
}

template <typename T, typename U, detail::enable_if_referenceable_t<T> = 0>
[[nodiscard]] constexpr auto forward_like(U&& u) noexcept -> detail::forward_like_t<T, U> {
  return static_cast<detail::forward_like_t<T, U>>(u);
}

template <typename E>
[[nodiscard]] constexpr auto to_underlying(E value) noexcept -> std::enable_if_t<std::is_enum_v<E>, std::underlying_type_t<E>> {
  return static_cast<std::underlying_type_t<E>>(value);
}

template <typename T, typename U, detail::require_standard_integer_pair_t<T, U> = 0>
[[nodiscard]] constexpr bool cmp_equal(T lhs, U rhs) noexcept {
  if constexpr (std::is_signed_v<T> == std::is_signed_v<U>) {
    return lhs == rhs;
  } else if constexpr (std::is_signed_v<T>) {
    return lhs >= 0 && static_cast<std::make_unsigned_t<T>>(lhs) == rhs;
  } else {
    return rhs >= 0 && lhs == static_cast<std::make_unsigned_t<U>>(rhs);
  }
}

template <typename T, typename U, detail::require_standard_integer_pair_t<T, U> = 0>
[[nodiscard]] constexpr bool cmp_not_equal(T lhs, U rhs) noexcept {
  return !cmp_equal(lhs, rhs);
}

template <typename T, typename U, detail::require_standard_integer_pair_t<T, U> = 0>
[[nodiscard]] constexpr bool cmp_less(T lhs, U rhs) noexcept {
  if constexpr (std::is_signed_v<T> == std::is_signed_v<U>) {
    return lhs < rhs;
  } else if constexpr (std::is_signed_v<T>) {
    return lhs < 0 || static_cast<std::make_unsigned_t<T>>(lhs) < rhs;
  } else {
    return rhs >= 0 && lhs < static_cast<std::make_unsigned_t<U>>(rhs);
  }
}

template <typename T, typename U, detail::require_standard_integer_pair_t<T, U> = 0>
[[nodiscard]] constexpr bool cmp_greater(T lhs, U rhs) noexcept {
  return cmp_less(rhs, lhs);
}

template <typename T, typename U, detail::require_standard_integer_pair_t<T, U> = 0>
[[nodiscard]] constexpr bool cmp_less_equal(T lhs, U rhs) noexcept {
  return !cmp_less(rhs, lhs);
}

template <typename T, typename U, detail::require_standard_integer_pair_t<T, U> = 0>
[[nodiscard]] constexpr bool cmp_greater_equal(T lhs, U rhs) noexcept {
  return !cmp_less(lhs, rhs);
}

template <typename R, typename T, detail::require_standard_integer_t<R> = 0, detail::require_standard_integer_t<T> = 0>
[[nodiscard]] constexpr bool in_range(T value) noexcept {
  return cmp_greater_equal(value, (std::numeric_limits<R>::min)()) && cmp_less_equal(value, (std::numeric_limits<R>::max)());
}

// https://artificial-mind.net/blog/2020/10/31/constexpr-for
template <auto Start, auto End, auto Inc = static_cast<decltype(Start)>(1), typename F, std::enable_if_t<detail::constexpr_for_traits<F, detail::constexpr_for_range<Start, End, Inc>>::value, int> = 0>
constexpr void constexpr_for(F&& f) {
  using range = detail::constexpr_for_range<Start, End, Inc>;
  detail::constexpr_for_impl<range::start, range::inc>(f, detail::constexpr_for_indices_t<range::start, range::end, range::inc>{});
}

} // namespace nstd

#endif // NEARGYE_NSTD_UTILITY_HPP
