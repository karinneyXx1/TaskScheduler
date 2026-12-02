#pragma once
#include "indexes.h"
#include "utility.h"

namespace task_scheduler_detail {

template <TSize Index, typename TValue>
class TTupleLeaf {
 public:
  template <typename U>
  explicit TTupleLeaf(U &&value) : value_(Forward<U>(value)) {}
  TValue value_;
};

template <typename TIndexes, typename... TTypes>
class TTupleImpl;

template <TSize... Indexes, typename... TTypes>
class TTupleImpl<TIndexSequence<Indexes...>, TTypes...>
    : private TTupleLeaf<Indexes, TTypes>... {
 public:
  template <typename... TValues>
  explicit TTupleImpl(TValues &&...values)
      : TTupleLeaf<Indexes, TTypes>(Forward<TValues>(values))... {
    static_assert(sizeof...(TValues) == sizeof...(TTypes),
                  "кол-во типов не совпадает с кол-вом значений");
  }

  template <TSize Index>
  auto Get() -> typename TTypeAt<Index, TTypeList<TTypes...>>::Type & {
    using TLeaf =
        TTupleLeaf<Index, typename TTypeAt<Index, TTypeList<TTypes...>>::Type>;
    return static_cast<TLeaf &>(*this).value_;
  }

  template <TSize Index>
  auto Get() const -> const
      typename TTypeAt<Index, TTypeList<TTypes...>>::Type & {
    using TLeaf =
        TTupleLeaf<Index, typename TTypeAt<Index, TTypeList<TTypes...>>::Type>;
    return static_cast<const TLeaf &>(*this).value_;
  }
};

template <typename... TTypes>
class TTuple
    : public TTupleImpl<TMakeIndexSequence<sizeof...(TTypes)>, TTypes...> {
 public:
  using TBase = TTupleImpl<TMakeIndexSequence<sizeof...(TTypes)>, TTypes...>;
  template <typename... TValues>
  explicit TTuple(TValues &&...values) : TBase(Forward<TValues>(values)...) {}
};

template <typename TList>
struct TTupleFromTypeList;

template <typename... TTypes>
struct TTupleFromTypeList<TTypeList<TTypes...>> {
  using Type = TTuple<TTypes...>;
};

template <typename TArgumentList>
struct TTupleFutureType {
 private:
  using TClearArgumentList = typename TRemoveCvRefTypeList<TArgumentList>::Type;
  using TClearTuple = typename TTupleFromTypeList<TClearArgumentList>::Type;

 public:
  using Type = typename TConditional<
      TAreAllLvalueReferences<TArgumentList>::Value,
      typename TConditional<TAreAllConstLvalueReferences<TArgumentList>::Value,
                            const TClearTuple &, TClearTuple &>::Type,
      TClearTuple>::Type;
};

}  // namespace task_scheduler_detail