#pragma once
#include "indexes.h"
#include "type_traits.h"

namespace task_scheduler_detail {

template <typename T>
struct TCallableTraits;

template <typename TResult, typename... TArgs>
struct TCallableTraits<TResult(TArgs...)> {
  static constexpr TSize count = sizeof...(TArgs);
  using TArguments = TTypeList<TArgs...>;
  template <TSize Index>
  using TArgument = typename TTypeAt<Index, TArguments>::Type;
};

template <typename TResult, typename... TArgs>
struct TCallableTraits<TResult (*)(TArgs...)>
    : TCallableTraits<TResult(TArgs...)> {};

template <typename TObject, typename TResult, typename... TArgs>
struct TCallableTraits<TResult (TObject::*)(TArgs...)>
    : TCallableTraits<TResult(TArgs...)> {};

template <typename TObject, typename TResult, typename... TArgs>
struct TCallableTraits<TResult (TObject::*)(TArgs...) const>
    : TCallableTraits<TResult(TArgs...)> {};

template <typename TObject, typename TResult, typename... TArgs>
struct TCallableTraits<TResult (TObject::*)(TArgs...) &>
    : TCallableTraits<TResult(TArgs...)> {};

template <typename TObject, typename TResult, typename... TArgs>
struct TCallableTraits<TResult (TObject::*)(TArgs...) const &>
    : TCallableTraits<TResult(TArgs...)> {};

template <typename TObject, typename TResult, typename... TArgs>
struct TCallableTraits<TResult (TObject::*)(TArgs...) &&>
    : TCallableTraits<TResult(TArgs...)> {};

template <typename TObject, typename TResult, typename... TArgs>
struct TCallableTraits<TResult (TObject::*)(TArgs...) const &&>
    : TCallableTraits<TResult(TArgs...)> {};

template <typename TCallable>
struct TCallableTraits
    : TCallableTraits<decltype(&TRemoveCvRefT<TCallable>::operator())> {};

}  // namespace task_scheduler_detail
