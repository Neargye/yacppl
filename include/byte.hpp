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

#ifndef NEARGYE_NSTD_BYTE_HPP
#define NEARGYE_NSTD_BYTE_HPP

#include <array>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <limits>
#include <memory>
#include <type_traits>

namespace nstd {

enum class byte : unsigned char {};

namespace detail {

template <typename I>
using is_byte_shift_count = std::bool_constant<std::is_integral_v<I> && !std::is_same_v<std::remove_cv_t<I>, bool>>;

template <typename I>
constexpr bool is_valid_byte_shift(I shift) noexcept {
  if constexpr (std::is_signed_v<I>) {
    if (shift < 0) {
      return false;
    }
  }
  return shift < static_cast<I>(std::numeric_limits<unsigned int>::digits);
}

template <typename I>
constexpr bool is_valid_byte_value(I value) noexcept {
  if constexpr (std::is_same_v<I, bool>) {
    return true;
  } else {
    using U = std::make_unsigned_t<I>;
    if constexpr (std::is_signed_v<I>) {
      if (value < 0) {
        return false;
      }
    }
    if constexpr (std::numeric_limits<U>::digits > std::numeric_limits<unsigned char>::digits) {
      return static_cast<U>(value) <= static_cast<U>((std::numeric_limits<unsigned char>::max)());
    } else {
      return true;
    }
  }
}

template <typename E>
inline constexpr bool is_byte_element_v = std::is_same_v<E, byte> || std::is_same_v<E, std::byte> || std::is_same_v<E, unsigned char> || std::is_same_v<E, char>;

inline constexpr std::size_t unknown_byte_capacity = (std::numeric_limits<std::size_t>::max)();

// Non-buffers get a void element, so the checks reject them through SFINAE.
template <typename Buffer>
struct byte_buffer {
  using element_type = void;
  static constexpr std::size_t capacity = 0;
};

template <typename E>
struct byte_buffer<E*> {
  using element_type = E;
  static constexpr std::size_t capacity = unknown_byte_capacity;
  static constexpr E* data(E* buffer) noexcept { return buffer; }
};

template <typename E>
struct byte_buffer<E* const> : byte_buffer<E*> {};

template <typename E, std::size_t N>
struct byte_buffer<E[N]> {
  using element_type = E;
  static constexpr std::size_t capacity = N;
  static constexpr E* data(E (&buffer)[N]) noexcept { return buffer; }
};

template <typename E, std::size_t N>
struct byte_buffer<std::array<E, N>> {
  using element_type = E;
  static constexpr std::size_t capacity = N;
  static constexpr E* data(std::array<E, N>& buffer) noexcept { return buffer.data(); }
};

template <typename E, std::size_t N>
struct byte_buffer<const std::array<E, N>> {
  using element_type = const E;
  static constexpr std::size_t capacity = N;
  static constexpr const E* data(const std::array<E, N>& buffer) noexcept { return buffer.data(); }
};

template <typename Buffer>
using byte_buffer_t = byte_buffer<std::remove_reference_t<Buffer>>;

template <typename Buffer>
inline constexpr bool is_writable_byte_buffer_v = is_byte_element_v<typename byte_buffer_t<Buffer>::element_type>;

template <typename Buffer>
inline constexpr bool is_readable_byte_buffer_v = is_byte_element_v<std::remove_const_t<typename byte_buffer_t<Buffer>::element_type>>;

template <typename T, typename Buffer, std::size_t = sizeof(T)>
using enable_if_byte_source_t = std::enable_if_t<is_writable_byte_buffer_v<Buffer> && std::is_trivially_copyable_v<T> && !std::is_volatile_v<T>>;

template <typename T, typename Buffer, std::size_t = sizeof(T)>
using enable_if_byte_destination_t = std::enable_if_t<is_readable_byte_buffer_v<Buffer> && std::is_trivially_copyable_v<T> && !std::is_const_v<T> && !std::is_volatile_v<T>>;

template <typename T, typename Buffer, typename R>
using enable_if_fits_t = std::enable_if_t<(sizeof(T) <= byte_buffer_t<Buffer>::capacity), R>;

template <typename T>
bool should_copy_bytes(void* dst, const void* src, std::size_t count, std::size_t capacity = unknown_byte_capacity) noexcept {
  if (count == 0) {
    return false;
  }
  // Division avoids overflowing count * sizeof(T).
  const bool fits = count <= capacity / sizeof(T);
  assert(fits && "nstd byte copy count exceeds the buffer size");
  assert(dst != nullptr && "nstd byte copy requires dst is not null");
  assert(src != nullptr && "nstd byte copy requires src is not null");
  return fits && dst != nullptr && src != nullptr;
}

template <typename T>
using byte_return_source_t = std::conditional_t<std::is_trivially_copy_constructible_v<T>, const T&, T&&>;

template <typename T, typename Buffer, std::size_t = sizeof(T)>
using enable_if_byte_return_t = std::enable_if_t<is_readable_byte_buffer_v<Buffer> && std::is_trivially_copyable_v<T> && !std::is_const_v<T> && !std::is_volatile_v<T> &&
                                                 std::is_default_constructible_v<T> && std::is_trivially_constructible_v<T, byte_return_source_t<T>>, T>;

} // namespace nstd::detail

template <typename I>
[[nodiscard]] constexpr auto to_byte(I value) noexcept -> std::enable_if_t<std::is_integral_v<I>, byte> {
  assert(detail::is_valid_byte_value(value) && "nstd::to_byte value out of range");
  return static_cast<byte>(value);
}

template <typename I = unsigned char>
[[nodiscard]] constexpr auto to_integer(byte b) noexcept -> std::enable_if_t<std::is_integral_v<I>, std::remove_cv_t<I>> {
  return static_cast<I>(b);
}

[[nodiscard]] constexpr byte operator~(byte b) noexcept {
  return static_cast<byte>(~static_cast<unsigned int>(b));
}

[[nodiscard]] constexpr byte operator|(byte lhs, byte rhs) noexcept {
  return static_cast<byte>(static_cast<unsigned int>(lhs) | static_cast<unsigned int>(rhs));
}

[[nodiscard]] constexpr byte operator&(byte lhs, byte rhs) noexcept {
  return static_cast<byte>(static_cast<unsigned int>(lhs) & static_cast<unsigned int>(rhs));
}

[[nodiscard]] constexpr byte operator^(byte lhs, byte rhs) noexcept {
  return static_cast<byte>(static_cast<unsigned int>(lhs) ^ static_cast<unsigned int>(rhs));
}

template <typename I>
[[nodiscard]] constexpr auto operator<<(byte b, I shift) noexcept -> std::enable_if_t<detail::is_byte_shift_count<I>::value, byte> {
  assert(detail::is_valid_byte_shift(shift) && "nstd::byte shift out of range");
  return static_cast<byte>(static_cast<unsigned int>(b) << static_cast<unsigned int>(shift));
}

template <typename I>
[[nodiscard]] constexpr auto operator>>(byte b, I shift) noexcept -> std::enable_if_t<detail::is_byte_shift_count<I>::value, byte> {
  assert(detail::is_valid_byte_shift(shift) && "nstd::byte shift out of range");
  return static_cast<byte>(static_cast<unsigned int>(b) >> static_cast<unsigned int>(shift));
}

constexpr byte& operator|=(byte& lhs, byte rhs) noexcept {
  return lhs = lhs | rhs;
}

constexpr byte& operator&=(byte& lhs, byte rhs) noexcept {
  return lhs = lhs & rhs;
}

constexpr byte& operator^=(byte& lhs, byte rhs) noexcept {
  return lhs = lhs ^ rhs;
}

template <typename I>
constexpr auto operator<<=(byte& b, I shift) noexcept -> std::enable_if_t<detail::is_byte_shift_count<I>::value, byte&> {
  return b = b << shift;
}

template <typename I>
constexpr auto operator>>=(byte& b, I shift) noexcept -> std::enable_if_t<detail::is_byte_shift_count<I>::value, byte&> {
  return b = b >> shift;
}

template <typename T, typename Buffer>
auto to_bytes(Buffer&& dst, const T* src, std::size_t count) noexcept -> detail::enable_if_byte_source_t<T, Buffer> {
  using buffer = detail::byte_buffer_t<Buffer>;
  auto* const bytes = buffer::data(dst);
  if (detail::should_copy_bytes<T>(bytes, src, count, buffer::capacity)) {
    static_cast<void>(std::memmove(bytes, src, count * sizeof(T)));
  }
}

// T may be an array, which is copied as a whole.
template <typename T, typename Buffer>
auto to_bytes(Buffer&& dst, const T& src) noexcept -> detail::enable_if_fits_t<T, Buffer, detail::enable_if_byte_source_t<T, Buffer>> {
  return ::nstd::to_bytes(dst, std::addressof(src), 1);
}

template <typename T, typename Buffer>
[[nodiscard]] auto from_bytes(Buffer&& src) noexcept(std::is_nothrow_default_constructible_v<T> && std::is_nothrow_constructible_v<T, detail::byte_return_source_t<T>>) -> detail::enable_if_fits_t<T, Buffer, detail::enable_if_byte_return_t<T, Buffer>> {
  const auto* const bytes = detail::byte_buffer_t<Buffer>::data(src);
  assert(bytes != nullptr && "nstd::from_bytes requires src is not null");
  // T() matches is_default_constructible_v; T{} can reject members with explicit default constructors.
  T dst = T();
  if (bytes != nullptr) {
    static_cast<void>(std::memcpy(static_cast<void*>(std::addressof(dst)), bytes, sizeof(T)));
  }
  return T(static_cast<detail::byte_return_source_t<T>>(dst));
}

template <typename T, typename Buffer>
auto from_bytes(T* dst, Buffer&& src, std::size_t count) noexcept -> detail::enable_if_byte_destination_t<T, Buffer> {
  using buffer = detail::byte_buffer_t<Buffer>;
  const auto* const bytes = buffer::data(src);
  if (detail::should_copy_bytes<T>(dst, bytes, count, buffer::capacity)) {
    static_cast<void>(std::memmove(static_cast<void*>(dst), bytes, count * sizeof(T)));
  }
}

// T may be an array, which is copied as a whole.
template <typename T, typename Buffer>
auto from_bytes(T& dst, Buffer&& src) noexcept -> detail::enable_if_fits_t<T, Buffer, detail::enable_if_byte_destination_t<T, Buffer>> {
  return ::nstd::from_bytes(std::addressof(dst), src, 1);
}

} // namespace nstd

#endif // NEARGYE_NSTD_BYTE_HPP
