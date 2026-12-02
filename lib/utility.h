#pragma once
#include "type_traits.h"

namespace task_scheduler_detail {

template <typename T>
constexpr typename TRemoveReference<T>::Type &&Move(T &&value) {
  return static_cast<typename TRemoveReference<T>::Type &&>(value);
}

template <typename T>
constexpr T &&Forward(typename TRemoveReference<T>::Type &value) {
  return static_cast<T &&>(value);
}

template <typename T>
constexpr T &&Forward(typename TRemoveReference<T>::Type &&value) {
  return static_cast<T &&>(value);
}

template <typename T> T &&DeclVal() noexcept;

template <typename T> const void *GetTypeTag() {
  static const int tag = 0;
  return &tag;
}

template <typename Func, typename Obj, typename... Args>
decltype(auto) InvokeMember(Func &&method, Obj &&object, Args &&...args) {
  if constexpr (TIsPointer<TRemoveCvRefT<Obj>>::Value) {
    return ((*Forward<Obj>(object)).*
            Forward<Func>(method))(Forward<Args>(args)...);
  } else {
    return (Forward<Obj>(object).*
            Forward<Func>(method))(Forward<Args>(args)...);
  }
}

template <typename TCallable, typename... Args>
decltype(auto) Invoke(TCallable &&callable, Args &&...args) {
  if constexpr (TIsMemberFunctionPointer<TRemoveCvRefT<TCallable>>::Value) {
    return InvokeMember(Forward<TCallable>(callable), Forward<Args>(args)...);
  } else {
    return Forward<TCallable>(callable)(Forward<Args>(args)...);
  }
}

} // namespace task_scheduler_detail