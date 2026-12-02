#pragma once

#include "type_traits.h"
namespace task_scheduler_detail {

template <TSize... Indexes>
struct TIndexSequence {};

template <TSize Count, TSize... Indexes>
struct TMakeIndexSequenceImpl
    : TMakeIndexSequenceImpl<Count - 1, Count - 1, Indexes...> {};

template <TSize... Indexes>
struct TMakeIndexSequenceImpl<0, Indexes...> {
  using Type = TIndexSequence<Indexes...>;
};

template <TSize Count>
using TMakeIndexSequence = typename TMakeIndexSequenceImpl<Count>::Type;

template <typename... TTypes>
struct TTypeList {};

template <TSize Index, typename TList>
struct TTypeAt;
template <typename THead, typename... TTail>
struct TTypeAt<0, TTypeList<THead, TTail...>> {
  using Type = THead;
};

template <TSize Index, typename THead, typename... TTail>
struct TTypeAt<Index, TTypeList<THead, TTail...>> {
  using Type = typename TTypeAt<Index - 1, TTypeList<TTail...>>::Type;
};

template <typename TList>
struct TTypeListSize;

template <typename... TTypes>
struct TTypeListSize<TTypeList<TTypes...>> {
  static constexpr TSize Value = sizeof...(TTypes);
};

template <typename TList>
struct TRemoveCvRefTypeList;

template <typename... TTypes>
struct TRemoveCvRefTypeList<TTypeList<TTypes...>> {
  using Type = TTypeList<TRemoveCvRefT<TTypes>...>;
};

template <typename TList>
struct TAreAllLvalueReferences;

template <>
struct TAreAllLvalueReferences<TTypeList<>> {
  static constexpr bool Value = true;
};

template <typename THead, typename... TTail>
struct TAreAllLvalueReferences<TTypeList<THead, TTail...>> {
  static constexpr bool Value =
      TIsLvalueReference<THead>::Value &&
      TAreAllLvalueReferences<TTypeList<TTail...>>::Value;
};

template <typename TList>
struct TAreAllConstLvalueReferences;
template <>
struct TAreAllConstLvalueReferences<TTypeList<>> {
  static constexpr bool Value = true;
};

template <typename THead, typename... TTail>
struct TAreAllConstLvalueReferences<TTypeList<THead, TTail...>> {
  static constexpr bool Value =
      TIsLvalueReference<THead>::Value &&
      TIsConst<typename TRemoveReference<THead>::Type>::Value &&
      TAreAllConstLvalueReferences<TTypeList<TTail...>>::Value;
};

}  // namespace task_scheduler_detail