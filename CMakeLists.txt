cmake_minimum_required(VERSION 3.20)
project(TaskScheduler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

FetchContent_Declare(
    cpr
    GIT_REPOSITORY https://github.com/libcpr/cpr.git
    GIT_TAG 1.11.0
)
FetchContent_MakeAvailable(cpr)

FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(json)

add_library(task_scheduler INTERFACE)
target_include_directories(task_scheduler INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/lib
)

add_executable(recommendation_app
    main.cpp
    app/recommendation_app.cpp
)
target_link_libraries(recommendation_app PRIVATE
    task_scheduler
    cpr::cpr
    nlohmann_json::nlohmann_json
)
target_include_directories(recommendation_app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/lib
    ${CMAKE_CURRENT_SOURCE_DIR}
)

enable_testing()

find_package(GTest CONFIG QUIET)
if (NOT GTest_FOUND)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(task_scheduler_tests
    tests/task_scheduler_tests.cpp
)
target_link_libraries(task_scheduler_tests PRIVATE
    task_scheduler
    GTest::gtest_main
)

add_executable(app_tests
    tests/app_tests.cpp
    app/recommendation_app.cpp
)
target_link_libraries(app_tests PRIVATE
    task_scheduler
    cpr::cpr
    nlohmann_json::nlohmann_json
    GTest::gtest_main
)
target_include_directories(app_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/lib
    ${CMAKE_CURRENT_SOURCE_DIR}
)

include(GoogleTest)
gtest_discover_tests(task_scheduler_tests)
gtest_discover_tests(app_tests)
