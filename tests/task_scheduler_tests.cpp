#include <gtest/gtest.h>

#include <memory>

#include "../lib/task_scheduler.h"

namespace {

template <typename TCallable>
void ExpectSchedulerExceptionMessage(TCallable &&callable,
                                     const char *expected_message) {
  try {
    callable();
    FAIL() << "Expected TTaskSchedulerException";
  } catch (const TTaskSchedulerException &exception) {
    EXPECT_STREQ(exception.what(), expected_message);
  } catch (...) {
    FAIL() << "Expected TTaskSchedulerException";
  }
}

class TMathBox {
 public:
  int Multiply(int left, int right) const { return left * right; }
};

TEST(TTaskSchedulerTest, LazyExecutionSkipsUnrelatedTasks) {
  TTaskScheduler scheduler;

  int dependency_runs = 0;
  int unrelated_runs = 0;

  TTask base = scheduler.Add([&]() {
    ++dependency_runs;
    return 40;
  });

  TTask derived = scheduler.Add([](const int &value) { return value + 2; },
                                base.GetFutureResult<const int &>());

  scheduler.Add([&]() {
    ++unrelated_runs;
    return 100;
  });

  EXPECT_EQ(derived.GetResultSync<int>(), 42);
  EXPECT_EQ(dependency_runs, 1);
  EXPECT_EQ(unrelated_runs, 0);
}

TEST(TTaskSchedulerTest, ExecuteAllRunsEachTaskOnce) {
  TTaskScheduler scheduler;

  int runs = 0;

  TTask first = scheduler.Add([&]() {
    ++runs;
    return 10;
  });

  scheduler.Add(
      [&](const int &value) {
        ++runs;
        return value + 5;
      },
      first.GetFutureResult<const int &>());

  scheduler.ExecuteAll();
  scheduler.ExecuteAll();

  EXPECT_EQ(runs, 2);
}

TEST(TTaskSchedulerTest, MemberFunctionPointerIsSupportedForObjects) {
  TTaskScheduler scheduler;

  TMathBox math_box;
  TTask task = scheduler.Add(&TMathBox::Multiply, math_box, 6, 7);

  EXPECT_EQ(task.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, MemberFunctionPointerIsSupportedForPointers) {
  TTaskScheduler scheduler;

  TMathBox math_box;
  TTask task = scheduler.Add(&TMathBox::Multiply, &math_box, 6, 7);

  EXPECT_EQ(task.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, VoidTasksExecuteThroughApply) {
  TTaskScheduler scheduler;

  int sink = 0;

  TTask source = scheduler.Add([]() { return 42; });

  TTask sink_task = source.Apply([&](const int &value) { sink = value; });

  scheduler.ExecuteAll();

  EXPECT_NO_THROW(sink_task.GetResultSync<void>());
  EXPECT_EQ(sink, 42);
}

TEST(TTaskSchedulerTest, ReferenceFutureCanBeReadManyTimes) {
  TTaskScheduler scheduler;

  TTask task = scheduler.Add([]() { return 7; });

  TFuture<const int &> future = task.GetFutureResult<const int &>();
  const int &first = future.Get();
  const int &second = future.Get();

  EXPECT_EQ(first, 7);
  EXPECT_EQ(second, 7);
  EXPECT_EQ(&first, &second);
}

TEST(TTaskSchedulerTest, MoveOnlyFutureCanBeConsumedOnlyOnce) {
  TTaskScheduler scheduler;

  TTask task = scheduler.Add([]() { return std::unique_ptr<int>(new int(9)); });

  TFuture<std::unique_ptr<int>> future =
      task.GetFutureResult<std::unique_ptr<int>>();
  std::unique_ptr<int> value = future.Get();

  ASSERT_TRUE(static_cast<bool>(value));
  EXPECT_EQ(*value, 9);
  EXPECT_THROW(future.Get(), TTaskSchedulerException);
}

TEST(TTaskSchedulerTest, CopyableValueFutureCanBeConsumedOnlyOnce) {
  TTaskScheduler scheduler;

  TTask task = scheduler.Add([]() { return 7; });

  TFuture<int> future = task.GetFutureResult<int>();

  EXPECT_EQ(future.Get(), 7);
  EXPECT_THROW(future.Get(), TTaskSchedulerException);
}

TEST(TTaskSchedulerTest, CopyableTaskResultCanBeConsumedOnlyOnceByValue) {
  TTaskScheduler scheduler;

  TTask task = scheduler.Add([]() { return 11; });

  EXPECT_EQ(task.GetResultSync<int>(), 11);
  EXPECT_THROW(task.GetResultSync<int>(), TTaskSchedulerException);
}

TEST(TTaskSchedulerTest, ResultTypeMismatchThrows) {
  TTaskScheduler scheduler;

  TTask task = scheduler.Add([]() { return 42; });

  ExpectSchedulerExceptionMessage(
      [&]() { task.GetResultSync<long>(); },
      "не соответствие типа возврата и ожидаемого значения");
}

TEST(TTaskSchedulerTest, FutureResultTypeMismatchThrows) {
  TTaskScheduler scheduler;

  TTask task = scheduler.Add([]() { return 42; });

  TFuture<long> future = task.GetFutureResult<long>();

  ExpectSchedulerExceptionMessage(
      [&]() { future.Get(); },
      "не соответствие типа возврата и ожидаемого значения");
}

TEST(TTaskSchedulerTest, VoidTaskRejectsNonVoidExtraction) {
  TTaskScheduler scheduler;

  TTask task = scheduler.Add([]() {});

  EXPECT_NO_THROW(task.GetResultSync<void>());
  ExpectSchedulerExceptionMessage(
      [&]() { task.GetResultSync<int>(); },
      "не соответствие типа возврата и ожидаемого значения");
}

TEST(TTaskSchedulerTest, EmptyFutureThrows) {
  TFuture<int> future;

  ExpectSchedulerExceptionMessage([&]() { future.Get(); },
                                  "Future не связана с задачей");
}

TEST(TTaskSchedulerTest, EmptyTaskGetResultThrows) {
  TTask task;

  ExpectSchedulerExceptionMessage([&]() { task.GetResultSync<int>(); },
                                  "Задача не привязана к узлу планировщика");
}

TEST(TTaskSchedulerTest, EmptyTaskGetFutureThrows) {
  TTask task;

  ExpectSchedulerExceptionMessage([&]() { task.GetFutureResult<int>(); },
                                  "Задача не привязана к узлу планировщика");
}

TEST(TTaskSchedulerTest, EmptyTaskApplyThrows) {
  TTask task;

  ExpectSchedulerExceptionMessage(
      [&]() { task.Apply([](const int &value) { return value; }); },
      "Задача не прикреплена к планировщику");
}

TEST(TTaskSchedulerTest, ApplySupportsReferenceArgument) {
  TTaskScheduler scheduler;

  TTask source = scheduler.Add([]() { return 21; });

  TTask applied = source.Apply([](const int &value) { return value * 2; });

  EXPECT_EQ(applied.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, ApplySupportsRvalueArgument) {
  TTaskScheduler scheduler;

  TTask source =
      scheduler.Add([]() { return std::unique_ptr<int>(new int(41)); });

  TTask applied =
      source.Apply([](std::unique_ptr<int> &&value) { return *value + 1; });

  EXPECT_EQ(applied.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, ApplySupportsTupleOfConstReferences) {
  TTaskScheduler scheduler;

  TTask source = scheduler.Add([]() { return TTuple<int, int>(19, 23); });

  TTask applied = source.Apply(
      [](const int &left, const int &right) { return left + right; });

  EXPECT_EQ(applied.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, ApplySupportsTupleWithMovedValue) {
  TTaskScheduler scheduler;

  TTask source = scheduler.Add([]() {
    return TTuple<int, std::unique_ptr<int>>(1,
                                             std::unique_ptr<int>(new int(41)));
  });

  TTask applied =
      source.Apply([](const int &left, std::unique_ptr<int> &&right) {
        return left + *right;
      });

  EXPECT_EQ(applied.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, ApplySupportsTupleWithMutableReferences) {
  TTaskScheduler scheduler;

  TTask source = scheduler.Add([]() { return TTuple<int, int>(20, 20); });

  TTask applied = source.Apply([](int &left, int &right) {
    ++left;
    ++right;
    return left + right;
  });

  EXPECT_EQ(applied.GetResultSync<int>(), 42);

  const TTuple<int, int> &tuple =
      source.GetResultSync<const TTuple<int, int> &>();
  EXPECT_EQ(tuple.Get<0>(), 21);
  EXPECT_EQ(tuple.Get<1>(), 21);
}

TEST(TTaskSchedulerTest, TaskCanBeRetriedAfterException) {
  TTaskScheduler scheduler;

  int runs = 0;
  TTask task = scheduler.Add([&]() {
    ++runs;
    if (runs == 1) {
      throw TTaskSchedulerException("Сбой");
    }
    return 42;
  });

  ExpectSchedulerExceptionMessage([&]() { task.GetResultSync<int>(); }, "Сбой");

  EXPECT_EQ(task.GetResultSync<int>(), 42);
  EXPECT_EQ(runs, 2);
}

TEST(TTaskSchedulerTest, DependencyCycleIsDetected) {
  TTaskScheduler scheduler;

  TTask first;
  TTask second;

  first = scheduler.Add([&]() { return second.GetResultSync<int>(); });

  second = scheduler.Add([&]() { return first.GetResultSync<int>(); });

  ExpectSchedulerExceptionMessage([&]() { first.GetResultSync<int>(); },
                                  "в графе обнаружен цикл!!");
}

TEST(TTaskSchedulerTest, UniqueFutureMovedToTaskThenGetResultSyncThrows) {
  TTaskScheduler scheduler;

  TTask task_a =
      scheduler.Add([]() { return std::unique_ptr<int>(new int(42)); });

  TFuture<std::unique_ptr<int>> future =
      task_a.GetFutureResult<std::unique_ptr<int>>();

  TTask task_b = scheduler.Add([](std::unique_ptr<int> &&val) { return *val; },
                               task_scheduler_detail::Move(future));

  scheduler.ExecuteAll();
  EXPECT_THROW(task_a.GetResultSync<std::unique_ptr<int>>(),
               TTaskSchedulerException);
}

struct TemplatedFunctor {
  template <typename T>
  T operator()(T val) const {
    return val * 2;
  }
};

TEST(TTaskSchedulerTest, AddWithTemplatedFunctor) {
  TTaskScheduler scheduler;
  TTask task = scheduler.Add(TemplatedFunctor{}, 21);
  EXPECT_EQ(task.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, AddWithMoveOnlyArgumentAndLvalueRef) {
  TTaskScheduler scheduler;

  int factor = 2;
  TTask task =
      scheduler.Add([](std::unique_ptr<int> val, int &f) { return *val * f; },
                    std::make_unique<int>(21), factor);

  EXPECT_EQ(task.GetResultSync<int>(), 42);
}
TEST(TTaskSchedulerTest, AddWithAutoAndAutoRef) {
  TTaskScheduler scheduler;

  int factor = 2;
  TTask task = scheduler.Add([](auto val, auto &f) { return *val * f; },
                             std::make_unique<int>(21), factor);

  EXPECT_EQ(task.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, ApplyTupleComputesSum) {
  TTaskScheduler scheduler;

  TTask source = scheduler.Add([]() { return TTuple<int, int>(15, 27); });

  TTask applied = source.Apply([](int a, int b) { return a + b; });

  EXPECT_EQ(applied.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, ApplyTupleComputesProduct) {
  TTaskScheduler scheduler;

  TTask source = scheduler.Add([]() { return TTuple<int, int>(6, 7); });

  TTask applied = source.Apply([](int a, int b) { return a * b; });

  EXPECT_EQ(applied.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, ApplySingleArgReturnsDouble) {
  TTaskScheduler scheduler;

  TTask source = scheduler.Add([]() { return 21; });

  TTask applied = source.Apply([](const int &val) { return val * 2; });

  EXPECT_EQ(applied.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, ApplyChainOfThree) {
  TTaskScheduler scheduler;

  TTask t1 = scheduler.Add([]() { return 10; });
  TTask t2 = t1.Apply([](const int &val) { return val + 5; });
  TTask t3 = t2.Apply([](const int &val) { return val * 2; });

  EXPECT_EQ(t3.GetResultSync<int>(), 30);
}

TEST(TTaskSchedulerTest, ApplyTupleWithStrings) {
  TTaskScheduler scheduler;

  TTask source = scheduler.Add(
      []() { return TTuple<std::string, std::string>("Hello", "World"); });

  TTask applied =
      source.Apply([](std::string a, std::string b) { return a + " " + b; });

  EXPECT_EQ(applied.GetResultSync<std::string>(), "Hello World");
}

TEST(TTaskSchedulerTest, ApplyVoidResult) {
  TTaskScheduler scheduler;

  int sink = 0;
  TTask source = scheduler.Add([]() { return TTuple<int, int>(20, 22); });
  TTask applied = source.Apply([&sink](int a, int b) { sink = a + b; });

  scheduler.ExecuteAll();

  EXPECT_NO_THROW(applied.GetResultSync<void>());
  EXPECT_EQ(sink, 42);
}

}  // namespace