#pragma once

namespace task_scheduler_detail {

using TSize = decltype(sizeof(0));

template <typename T> struct TRemoveReference {
  using Type = T;
};
template <typename T> struct TRemoveReference<T &> {
  using Type = T;
};
template <typename T> struct TRemoveReference<T &&> {
  using Type = T;
};

template <typename T> struct TRemoveConst {
  using Type = T;
};
template <typename T> struct TRemoveConst<const T> {
  using Type = T;
};

template <typename T> struct TIsConst {
  static constexpr bool Value = false;
};
template <typename T> struct TIsConst<const T> {
  static constexpr bool Value = true;
};

template <typename T> struct TRemoveVolatile {
  using Type = T;
};
template <typename T> struct TRemoveVolatile<volatile T> {
  using Type = T;
};

template <typename T> struct TRemoveCv {
  using Type = typename TRemoveVolatile<typename TRemoveConst<T>::Type>::Type;
};

template <typename T>
using TRemoveCvRefT =
    typename TRemoveCv<typename TRemoveReference<T>::Type>::Type;

template <typename T> struct TDecay {
  using Type = TRemoveCvRefT<T>;
};

template <typename Res, typename... Args> struct TDecay<Res(Args...)> {
  using Type = Res (*)(Args...);
};

template <typename T, TSize N> struct TDecay<T[N]> {
  using Type = T *;
};

template <typename T> using TDecayT = typename TDecay<T>::Type;

template <bool Condition, typename TTrue, typename TFalse> struct TConditional {
  using Type = TTrue;
};

template <typename TTrue, typename TFalse>
struct TConditional<false, TTrue, TFalse> {
  using Type = TFalse;
};

template <typename T> struct TIsVoid {
  static constexpr bool Value = false;
};

template <> struct TIsVoid<void> {
  static constexpr bool Value = true;
};

template <typename T> struct TIsLvalueReference {
  static constexpr bool Value = false;
};

template <typename T> struct TIsLvalueReference<T &> {
  static constexpr bool Value = true;
};

template <typename T> struct TIsRvalueReference {
  static constexpr bool Value = false;
};
template <typename T> struct TIsRvalueReference<T &&> {
  static constexpr bool Value = true;
};

template <typename T> struct TIsPointer {
  static constexpr bool Value = false;
};
template <typename T> struct TIsPointer<T *> {
  static constexpr bool Value = true;
};

template <typename T> struct TIsMemberFunctionPointer {
  static constexpr bool Value = false;
};

template <typename Obj, typename Res, typename... Args>
struct TIsMemberFunctionPointer<Res (Obj::*)(Args...)> {
  static constexpr bool Value = true;
};

template <typename Obj, typename Res, typename... Args>
struct TIsMemberFunctionPointer<Res (Obj::*)(Args...) const> {
  static constexpr bool Value = true;
};

template <typename Obj, typename Res, typename... Args>
struct TIsMemberFunctionPointer<Res (Obj::*)(Args...) &> {
  static constexpr bool Value = true;
};

template <typename Obj, typename Res, typename... Args>
struct TIsMemberFunctionPointer<Res (Obj::*)(Args...) const &> {
  static constexpr bool Value = true;
};

template <typename Obj, typename Res, typename... Args>
struct TIsMemberFunctionPointer<Res (Obj::*)(Args...) &&> {
  static constexpr bool Value = true;
};

template <typename Obj, typename Res, typename... Args>
struct TIsMemberFunctionPointer<Res (Obj::*)(Args...) const &&> {
  static constexpr bool Value = true;
};

} // namespace task_scheduler_detail