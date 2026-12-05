cmake_minimum_required(VERSION 3.16)
project(WorkoutTracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Network Sql Widgets Charts Test)

# 1. Серверная часть
add_executable(WorkoutServer
    server/main_server.cpp
    server/workout_server.hpp
    server/workout_server.cpp
    server/workout_storage.hpp
    server/workout_storage.cpp
    server/stats_calculator.hpp
    server/stats_calculator.cpp
    server/exercise_api_client.hpp
    server/exercise_api_client.cpp
)
target_include_directories(WorkoutServer PRIVATE server)
target_link_libraries(WorkoutServer PRIVATE Qt6::Core Qt6::Network Qt6::Sql)

# 2. Клиентская часть (GUI)
add_executable(WorkoutClient
    client/main_client.cpp
    client/mainwindow.hpp
    client/mainwindow.cpp
)
target_include_directories(WorkoutClient PRIVATE client)
target_link_libraries(WorkoutClient PRIVATE Qt6::Widgets Qt6::Charts Qt6::Network)

# 3. Модульные тесты (только логика, без GUI)
enable_testing()
add_executable(WorkoutTests
    tests/test_workout.cpp
    server/workout_server.hpp
    server/workout_server.cpp
    server/workout_storage.hpp
    server/workout_storage.cpp
    server/stats_calculator.hpp
    server/stats_calculator.cpp
    server/exercise_api_client.hpp
    server/exercise_api_client.cpp
)
target_include_directories(WorkoutTests PRIVATE server)
target_compile_options(WorkoutTests PRIVATE --coverage -O0 -g)
target_link_options(WorkoutTests PRIVATE --coverage)
target_link_libraries(WorkoutTests PRIVATE Qt6::Core Qt6::Network Qt6::Sql Qt6::Test)

add_test(NAME WorkoutTests COMMAND WorkoutTests)
