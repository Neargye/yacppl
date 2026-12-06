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

#ifndef NEARGYE_NSTD_CONCEPTS_HPP
#define NEARGYE_NSTD_CONCEPTS_HPP

#include <cstddef>
#include <type_traits>

namespace nstd {

namespace detail {

template <typename T>
struct is_null_pointer : std::is_same<typename std::remove_cv<T>::type, std::nullptr_t> {};

template <typename T>
using remove_ref_t = typename std::remove_reference<T>::type;

template <typename T, bool C>
using type_concept_t = typename std::enable_if<C, T>::type;

// Checks a single-parameter trait on T with references removed.
template <typename T, template <typename> class Trait>
using trait_concept_t = type_concept_t<T, Trait<remove_ref_t<T>>::value>;

} // namespace nstd::detail

template <typename T>
using RValue = detail::type_concept_t<T, std::is_rvalue_reference<T&&>::value && !std::is_const<detail::remove_ref_t<T>>::value>&&;

template <typename T>
using LValue = detail::type_concept_t<T, std::is_lvalue_reference<T&&>::value>;

template <typename T>
using Reference = detail::type_concept_t<T, std::is_reference<T>::value>;

template <typename T>
using Const = detail::trait_concept_t<T, std::is_const>;

template <typename T>
using NotConst = detail::type_concept_t<T, !std::is_const<detail::remove_ref_t<T>>::value>;

template <typename T>
using Volatile = detail::trait_concept_t<T, std::is_volatile>;

template <typename T>
using NotVolatile = detail::type_concept_t<T, !std::is_volatile<detail::remove_ref_t<T>>::value>;

template <typename T>
using Void = detail::trait_concept_t<T, std::is_void>;

template <typename T>
using NullPointer = detail::trait_concept_t<T, detail::is_null_pointer>;

template <typename T>
using Arithmetic = detail::trait_concept_t<T, std::is_arithmetic>;

template <typename T>
using Integral = detail::trait_concept_t<T, std::is_integral>;

template <typename T>
using SignedIntegral = detail::type_concept_t<T, std::is_integral<detail::remove_ref_t<T>>::value && std::is_signed<detail::remove_ref_t<T>>::value>;

template <typename T>
using UnsignedIntegral = detail::type_concept_t<T, std::is_integral<detail::remove_ref_t<T>>::value && std::is_unsigned<detail::remove_ref_t<T>>::value>;

template <typename T>
using FloatingPoint = detail::trait_concept_t<T, std::is_floating_point>;

template <typename T>
using Enum = detail::trait_concept_t<T, std::is_enum>;

template <typename T>
using Pointer = detail::trait_concept_t<T, std::is_pointer>;

template <typename T>
using MemberPointer = detail::trait_concept_t<T, std::is_member_pointer>;

template <typename T>
using Array = detail::trait_concept_t<T, std::is_array>;

template <typename T>
using Function = detail::trait_concept_t<T, std::is_function>;

template <typename T>
using Object = detail::trait_concept_t<T, std::is_object>;

template <typename T>
using Scalar = detail::trait_concept_t<T, std::is_scalar>;

template <typename T>
using Class = detail::trait_concept_t<T, std::is_class>;

template <typename T>
using Union = detail::trait_concept_t<T, std::is_union>;

template <typename T>
using TriviallyCopyable = detail::trait_concept_t<T, std::is_trivially_copyable>;

template <typename T, typename... Args>
using Constructible = detail::type_concept_t<T, std::is_constructible<T, Args...>::value>;

template <typename T, typename... Args>
using NothrowConstructible = detail::type_concept_t<T, std::is_nothrow_constructible<T, Args...>::value>;

template <typename T>
using DefaultConstructible = detail::type_concept_t<T, std::is_default_constructible<T>::value>;

template <typename T>
using CopyConstructible = detail::type_concept_t<T, std::is_copy_constructible<T>::value>;

template <typename T>
using MoveConstructible = detail::type_concept_t<T, std::is_move_constructible<T>::value>;

template <typename T>
using Destructible = detail::type_concept_t<T, std::is_destructible<T>::value>;

template <typename T>
using NothrowDestructible = detail::type_concept_t<T, std::is_nothrow_destructible<T>::value>;

template <typename T, typename U>
using Assignable = detail::type_concept_t<T, std::is_assignable<T, U>::value>;

template <typename T, typename U>
using NothrowAssignable = detail::type_concept_t<T, std::is_nothrow_assignable<T, U>::value>;

template <typename T>
using CopyAssignable = detail::type_concept_t<T, std::is_copy_assignable<T>::value>;

template <typename T>
using MoveAssignable = detail::type_concept_t<T, std::is_move_assignable<T>::value>;

template <typename T, typename U>
using Same = detail::type_concept_t<T, std::is_same<T, U>::value>;

template <typename T, typename To>
using ConvertibleTo = detail::type_concept_t<T, std::is_convertible<T, To>::value>;

} // namespace nstd

#endif // NEARGYE_NSTD_CONCEPTS_HPP
