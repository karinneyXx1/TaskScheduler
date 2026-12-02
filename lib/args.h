#pragma once
#include "type_traits.h"
#include "utility.h"

template <typename T>
class TFuture;

namespace task_scheduler_detail {

template <typename T>
struct TIsFuture {
  static constexpr bool Value = false;
};

template <typename T>
struct TIsFuture<TFuture<T>> {
  static constexpr bool Value = true;
};

template <typename T>
class TValueArgument {
 public:
  using TClear = TRemoveCvRefT<T>;
  using TRes = typename TConditional<TIsLvalueReference<T>::Value, TClear &,
                                     TClear &&>::Type;

  explicit TValueArgument(T &&value) : value_(Forward<T>(value)) {}
  TRes Get() {
    if constexpr (TIsLvalueReference<T>::Value) {
      return value_;
    } else {
      return Move(value_);
    }
  }

 private:
  TClear value_;
};

template <typename T>
class TFutureArgument {
 public:
  using TRes = decltype(DeclVal<TFuture<T> &>().Get());

  explicit TFutureArgument(TFuture<T> future) : future_(Move(future)) {}

  TRes Get() { return future_.Get(); }

 private:
  TFuture<T> future_;
};

template <typename TFutureType>
struct TFutureValueType;

template <typename T>
struct TFutureValueType<TFuture<T>> {
  using Type = T;
};

template <typename T, bool IsFuture = TIsFuture<TRemoveCvRefT<T>>::Value>
struct TArgumentSelector {
  using Type = TValueArgument<T>;
};

template <typename T>
struct TArgumentSelector<T, true> {
  using Type =
      TFutureArgument<typename TFutureValueType<TRemoveCvRefT<T>>::Type>;
};

template <typename T>
using TArgumentHolder = typename TArgumentSelector<T>::Type;

template <typename T>
TArgumentHolder<T> MakeArgumentHolder(T &&value) {
  return TArgumentHolder<T>(Forward<T>(value));
}

}  // namespace task_scheduler_detail