cmake_minimum_required(VERSION 3.10)
project(MigrationSim)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)

add_executable(migration_sim
    src/main.cpp
    "src/Process Load Simulator - Idrees/Machine.cpp"
    "src/Process Load Simulator - Idrees/MachineManager.cpp"
    "src/Process Load Simulator - Idrees/Process.cpp"
    "src/Process Load Simulator - Idrees/ProcessManager.cpp"
    "src/Process Migration Recommender - Nishaat/Monitor.cpp"
    "src/Process Migration Recommender - Nishaat/Scheduler.cpp"
    "src/Process Migration Engine - Humza/MigrationManager.cpp"
    "src/Process Migration Engine - Humza/Synchronization.cpp"
)

target_include_directories(migration_sim PRIVATE include)
target_link_libraries(migration_sim Threads::Threads)