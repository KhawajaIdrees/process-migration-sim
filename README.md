# Process Load Simulator - Idrees

A C++17 console program for managing simulated processes on a fixed three-machine
cluster. It supports creating, viewing, and deleting processes, and reports each
machine's summed process CPU load, memory utilization, and combined total-load score.
Total load is the average of CPU load and memory utilization, capped at 100%. CPU
load itself is the sum of process CPU percentages and is limited to 100% per machine.
When a process brings a machine to 100% CPU, the program recommends adding the next
process to another machine.

## Team
| Name | Roll No | Module |
|------|---------|--------|
| Muhammad Idrees | 097 | ... |
| Nishaat Ali | 066 | ... |
| Aryan Khan | 041 | ... |
| Humza Jaffar | 026 | ... |

## Features
- Create, view, and delete simulated processes; each machine's CPU load is limited to 100%
- View process CPU, memory, and status
- View per-machine CPU load, memory utilization, and total-load score
- Simulated process memory pages and machine-table mutex protection

Automatic migration, checkpointing, and rollback are implemented. Automatic
migration is triggered only when a machine's combined total load (the average of
CPU load and memory utilization) exceeds the configured threshold, which defaults
to 80%.

## Requirements
- C++17 compiler (g++ 9+ or MSVC 2019+)
- CMake 3.10+

## Build and Run
mkdir build && cd build
cmake ..
cmake --build .
./migration_sim        (Windows: migration_sim.exe)

## Project Structure
- `src/main.cpp`: program entry point
- `src/Process Load Simulator - Idrees/`: the four implementation files
- `include/Process Load Simulator - Idrees/`: the four matching header files
- `tests/`, `logs/`, `docs/`: supporting project folders

## How to Use
Use the menu to create, view, or delete processes, or select “Show machine load”
to compare the machines.

## Tests
No automated tests are currently configured.

## Git Workflow
Create a branch per feature, open a pull request, one teammate reviews, then merge.
Never push directly to main.