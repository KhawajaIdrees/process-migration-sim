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
    "src/Process Migration Reporting - Aryan/Logger.cpp"
    "src/Process Migration Reporting - Aryan/MigrationHistory.cpp"
    "src/Process Migration Reporting - Aryan/MigrationReporter.cpp"
)

target_include_directories(migration_sim PRIVATE include)
target_link_libraries(migration_sim Threads::Threads)

include(CTest)
if(BUILD_TESTING)
    add_executable(aryan_reporting_tests
        tests/aryan_reporting_test.cpp
        "src/Process Migration Reporting - Aryan/Logger.cpp"
        "src/Process Migration Reporting - Aryan/MigrationHistory.cpp"
        "src/Process Migration Reporting - Aryan/MigrationReporter.cpp"
    )
    target_include_directories(aryan_reporting_tests PRIVATE include)
    add_test(NAME aryan_reporting_tests COMMAND aryan_reporting_tests)

    add_executable(load_threshold_tests
        tests/load_threshold_test.cpp
        "src/Process Load Simulator - Idrees/Machine.cpp"
        "src/Process Load Simulator - Idrees/MachineManager.cpp"
        "src/Process Load Simulator - Idrees/Process.cpp"
        "src/Process Load Simulator - Idrees/ProcessManager.cpp"
        "src/Process Migration Recommender - Nishaat/Monitor.cpp"
        "src/Process Migration Recommender - Nishaat/Scheduler.cpp"
        "src/Process Migration Engine - Humza/MigrationManager.cpp"
        "src/Process Migration Engine - Humza/Synchronization.cpp"
    )
    target_include_directories(load_threshold_tests PRIVATE include)
    target_link_libraries(load_threshold_tests Threads::Threads)
    add_test(NAME load_threshold_tests COMMAND load_threshold_tests)

    add_executable(waiting_queue_tests
        tests/waiting_queue_test.cpp
        "src/Process Load Simulator - Idrees/Machine.cpp"
        "src/Process Load Simulator - Idrees/MachineManager.cpp"
        "src/Process Load Simulator - Idrees/Process.cpp"
        "src/Process Load Simulator - Idrees/ProcessManager.cpp"
    )
    target_include_directories(waiting_queue_tests PRIVATE include)
    target_link_libraries(waiting_queue_tests Threads::Threads)
    add_test(NAME waiting_queue_tests COMMAND waiting_queue_tests)
endif()
