#pragma once

#include <memory>
#include <vector>

#include "task_scheduler_detail.h"

class TTaskScheduler;
class TTask;

template <typename T>
class TFuture;

template <typename... TTypes>
using TTuple = task_scheduler_detail::TTuple<TTypes...>;

template <typename T>
class TFuture {
 public:
  TFuture() = default;

  T Get() {
    if (node_ == nullptr) {
      throw TTaskSchedulerException("Future не связана с задачей");
    }
    return node_->template ExtractResult<T>();
  }

 private:
  explicit TFuture(std::shared_ptr<task_scheduler_detail::TTaskNodeBase> node)
      : node_(task_scheduler_detail::Move(node)) {}

  std::shared_ptr<task_scheduler_detail::TTaskNodeBase> node_;

  friend class TTask;
};

class TTask {
 public:
  TTask() = default;

  template <typename T>
  T GetResultSync() {
    if (node_ == nullptr) {
      throw TTaskSchedulerException("Задача не привязана к узлу планировщика");
    }
    return node_->template ExtractResult<T>();
  }

  template <typename T>
  TFuture<T> GetFutureResult() const {
    if (node_ == nullptr) {
      throw TTaskSchedulerException("Задача не привязана к узлу планировщика");
    }
    return TFuture<T>(node_);
  }

  template <typename TCallable>
  TTask Apply(TCallable &&callable) const;

 private:
  TTask(TTaskScheduler *scheduler,
        std::shared_ptr<task_scheduler_detail::TTaskNodeBase> node)
      : scheduler_(scheduler), node_(task_scheduler_detail::Move(node)) {}

  TTaskScheduler *scheduler_ = nullptr;
  std::shared_ptr<task_scheduler_detail::TTaskNodeBase> node_;

  friend class TTaskScheduler;
};

class TTaskScheduler {
 public:
  template <typename TCallable, typename... TArgs>
  TTask Add(TCallable &&callable, TArgs &&...args) {
    using TclearCallable = task_scheduler_detail::TDecayT<TCallable>;
    using TNode = task_scheduler_detail::TTaskNode<
        decltype(task_scheduler_detail::Invoke(
            task_scheduler_detail::DeclVal<TclearCallable &>(),
            task_scheduler_detail::DeclVal<
                typename task_scheduler_detail::TArgumentHolder<
                    TArgs>::TRes>()...)),
        TclearCallable, task_scheduler_detail::TArgumentHolder<TArgs>...>;

    std::shared_ptr<TNode> node(
        new TNode(task_scheduler_detail::Forward<TCallable>(callable),
                  task_scheduler_detail::MakeArgumentHolder(
                      task_scheduler_detail::Forward<TArgs>(args))...));

    nodes_.push_back(node);
    return TTask(this, node);
  }

  void ExecuteAll() {
    for (task_scheduler_detail::TSize index = 0; index < nodes_.size();
         ++index) {
      nodes_[index]->Execute();
    }
  }

 private:
  std::vector<std::shared_ptr<task_scheduler_detail::TTaskNodeBase>> nodes_;
};

template <typename TCallable>
TTask TTask::Apply(TCallable &&callable) const {
  using TTraits = task_scheduler_detail::TCallableTraits<
      task_scheduler_detail::TRemoveCvRefT<TCallable>>;

  static_assert(
      TTraits::count != 0,
      "Apply ожидает вызываемый объект как минимум с одним аргументом");

  if (scheduler_ == nullptr) {
    throw TTaskSchedulerException("Задача не прикреплена к планировщику");
  }

  if constexpr (TTraits::count == 1) {
    using TArgument = typename TTraits::template TArgument<0>;
    return scheduler_->Add(task_scheduler_detail::Forward<TCallable>(callable),
                           GetFutureResult<TArgument>());
  } else {
    using TClearCallable = task_scheduler_detail::TDecayT<TCallable>;
    using TArgumentList = typename TTraits::TArguments;
    using TWrapper = task_scheduler_detail::TTupleApplyCallable<TClearCallable,
                                                                TArgumentList>;
    using TExpcTuple = typename TWrapper::TReqTuple;

    return scheduler_->Add(
        TWrapper(task_scheduler_detail::Forward<TCallable>(callable)),
        GetFutureResult<TExpcTuple>());
  }
}