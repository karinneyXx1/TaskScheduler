#pragma once
#include <memory>

#include "indexes.h"
#include "task_scheduler_exception.h"
#include "utility.h"

namespace task_scheduler_detail {

class TTaskNodeBase {
 public:
  virtual ~TTaskNodeBase() = default;

  bool IsExecuted() const { return state_ == States::Completed; }

  void Execute() {
    if (state_ == States::Completed) {
      return;
    }
    if (state_ == States::Running) {
      throw TTaskSchedulerException("в графе обнаружен цикл!!");
    }
    state_ = States::Running;
    try {
      Compute();
      state_ = States::Completed;
    } catch (...) {
      state_ = States::NotStarted;
      throw;
    }
  }

  template <typename TExpec>
  TExpec ExtractResult() {
    using TClearExpec = TRemoveCvRefT<TExpec>;
    Execute();
    if constexpr (TIsVoid<TClearExpec>::Value) {
      if (!IsVoidResult()) {
        throw TTaskSchedulerException(
            "не соответствие типа возврата и ожидаемого значения");
      }
      return;
    } else {
      ValidateExpcType<TClearExpec>();
      TClearExpec *result_ptr = static_cast<TClearExpec *>(GetResultPointer());
      if (result_ptr == nullptr) {
        throw TTaskSchedulerException("результат задачи не валиден");
      }
      if constexpr (TIsLvalueReference<TExpec>::Value) {
        MoveAvailable();
        return static_cast<TExpec>(*result_ptr);
      } else if constexpr (TIsRvalueReference<TExpec>::Value) {
        MoveAvailable();
        value_was_moved_ = true;
        return static_cast<TExpec>(Move(*result_ptr));
      } else {
        MoveAvailable();
        value_was_moved_ = true;
        return TClearExpec(Move(*result_ptr));
      }
    }
  }

 protected:
  virtual void Compute() = 0;
  virtual const void *GetStTypeTag() const = 0;
  virtual void *GetResultPointer() = 0;
  virtual bool IsVoidResult() const = 0;

 private:
  enum class States { NotStarted, Running, Completed };

  template <typename TClearExpc>
  void ValidateExpcType() const {
    if (IsVoidResult() || GetStTypeTag() != GetTypeTag<TClearExpc>()) {
      throw TTaskSchedulerException(
          "не соответствие типа возврата и ожидаемого значения");
    }
  }

  void MoveAvailable() const {
    if (value_was_moved_) {
      throw TTaskSchedulerException("результат задачи уже был перемещен");
    }
  }

  States state_ = States::NotStarted;
  bool value_was_moved_ = false;
};

template <TSize Index, typename TArgument>
class TArgumentLeaf {
 public:
  explicit TArgumentLeaf(TArgument argument) : argument_(Move(argument)) {}
  TArgument &GetArg() { return argument_; }

 private:
  TArgument argument_;
};

template <typename TIndexes, typename... TArguments>
class TArgumentPackImpl;

template <TSize... Indexes, typename... TArguments>
class TArgumentPackImpl<TIndexSequence<Indexes...>, TArguments...>
    : private TArgumentLeaf<Indexes, TArguments>... {
 public:
  explicit TArgumentPackImpl(TArguments... arguments)
      : TArgumentLeaf<Indexes, TArguments>(Move(arguments))... {}

  template <TSize Index>
  auto Get()
      -> decltype(static_cast<TArgumentLeaf<
                      Index,
                      typename TTypeAt<Index, TTypeList<TArguments...>>::Type>
                                  &>(*this)
                      .GetArg()
                      .Get()) {
    using TLeaf =
        TArgumentLeaf<Index,
                      typename TTypeAt<Index, TTypeList<TArguments...>>::Type>;
    return static_cast<TLeaf &>(*this).GetArg().Get();
  }
};

template <typename... TArguments>
using TArgumentPack =
    TArgumentPackImpl<TMakeIndexSequence<sizeof...(TArguments)>, TArguments...>;

template <typename TFuncResult, typename TCallable, typename... TArguments>
class TTaskNode : public TTaskNodeBase {
 public:
  using TResult = TRemoveCvRefT<TFuncResult>;
  TTaskNode(TCallable callable, TArguments... arguments)
      : callable_(Move(callable)), arguments_(Move(arguments)...) {}

 protected:
  void Compute() override {
    result_ = std::unique_ptr<TResult>(
        new TResult(Call(TMakeIndexSequence<sizeof...(TArguments)>())));
  }

  const void *GetStTypeTag() const override { return GetTypeTag<TResult>(); }

  void *GetResultPointer() override { return result_.get(); }
  bool IsVoidResult() const override { return false; }

 private:
  template <TSize... Indexes>
  TFuncResult Call(TIndexSequence<Indexes...>) {
    return Invoke(callable_, arguments_.template Get<Indexes>()...);
  }
  TCallable callable_;
  TArgumentPack<TArguments...> arguments_;
  std::unique_ptr<TResult> result_;
};

template <typename TCallable, typename... TArguments>
class TTaskNode<void, TCallable, TArguments...> : public TTaskNodeBase {
 public:
  TTaskNode(TCallable callable, TArguments... arguments)
      : callable_(Move(callable)), arguments_(Move(arguments)...) {}

 protected:
  void Compute() override { Call(TMakeIndexSequence<sizeof...(TArguments)>()); }
  const void *GetStTypeTag() const override { return GetTypeTag<void>(); }
  void *GetResultPointer() override { return nullptr; }
  bool IsVoidResult() const override { return true; }

 private:
  template <TSize... Indexes>
  void Call(TIndexSequence<Indexes...>) {
    Invoke(callable_, arguments_.template Get<Indexes>()...);
  }
  TCallable callable_;
  TArgumentPack<TArguments...> arguments_;
};

}  // namespace task_scheduler_detail