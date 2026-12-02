#pragma once
#include "tuple.h"
#include "utility.h"

namespace task_scheduler_detail {

template <typename TCallable, typename TArgumentList>
class TTupleApplyCallable {
 public:
  using TReqTuple = typename TTupleFutureType<TArgumentList>::Type;

  explicit TTupleApplyCallable(TCallable callable)
      : сallable_(Move(callable)) {}

  decltype(auto) operator()(TReqTuple tuple) {
    return Call(tuple,
                TMakeIndexSequence<TTypeListSize<TArgumentList>::Value>());
  }

 private:
  template <typename TExpectedArg, typename TValue>
  static decltype(auto) CastArg(TValue &value) {
    if constexpr (TIsLvalueReference<TExpectedArg>::Value) {
      return static_cast<TExpectedArg>(value);
    } else if constexpr (TIsRvalueReference<TExpectedArg>::Value) {
      return static_cast<TExpectedArg>(Move(value));
    } else {
      return TRemoveCvRefT<TExpectedArg>(Move(value));
    }
  }

  template <typename TTupleType, TSize... Indexes>
  decltype(auto) Call(TTupleType &tuple, TIndexSequence<Indexes...>) {
    return Invoke(сallable_,
                  CastArg<typename TTypeAt<Indexes, TArgumentList>::Type>(
                      tuple.template Get<Indexes>())...);
  }

  TCallable сallable_;
};

}  // namespace task_scheduler_detail