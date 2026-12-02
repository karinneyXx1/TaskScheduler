# TaskScheduler

Библиотека на C++17 для отложенного выполнения задач с зависимостями. Результаты передаются между задачами через `TFuture<T>`.

## Возможности

- Регистрация функций и лямбд через `Add()`.
- Получение результата через `GetResultSync()` и `GetFutureResult()`.
- Добавление зависимого шага через `Apply()` и выполнение всех задач через `ExecuteAll()`.

## Сборка

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```
