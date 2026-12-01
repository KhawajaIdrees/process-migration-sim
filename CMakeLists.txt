cmake_minimum_required(VERSION 3.10)
project(MigrationSim)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)

add_executable(migration_sim
    src/main.cpp
    src/Machine.cpp
    src/MachineManager.cpp
    src/Process.cpp
    src/ProcessManager.cpp
)

target_include_directories(migration_sim PRIVATE include)
target_link_libraries(migration_sim Threads::Threads)