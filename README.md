# Process Migration System with Resource-Aware Scheduling

Term project for Operating Systems (BSIT-5A), Bahria University Islamabad, E8 Campus.
Instructor: Sir Faisal Imran

## Team
| Name | Roll No | Module |
|------|---------|--------|
| Muhammad Idrees | 097 | ... |
| Nishaat Ali | 066 | ... |
| Aryan Khan | 041 | ... |
| Humza Jaffar | 026 | ... |

## About
A C++17 simulation of a 3-machine cluster. A scheduler monitors load,
detects an overloaded machine, and migrates its heaviest process to the
least-loaded machine using pre-copy migration. No real OS processes are
migrated; machines, processes and memory are simulated objects.

## Features
- Create / view / delete processes (PID, CPU %, memory, status)
- Load monitoring with configurable overload threshold (default 80%)
- Resource-aware scheduler (heaviest process -> lightest machine)
- Pre-copy migration with dirty pages, freeze, resume
- Checkpoint/restore and rollback on failure
- Migration logs with timestamps, data copied, freeze time

## OS Concepts Used
PCB and process states, load balancing, mutexes / condition variables /
semaphores, ordered locking for deadlock avoidance, dirty-page tracking,
checkpointing.

## Requirements
- C++17 compiler (g++ 9+ or MSVC 2019+)
- CMake 3.10+

## Build and Run
mkdir build && cd build
cmake ..
cmake --build .
./migration_sim        (Windows: migration_sim.exe)

## Project Structure
src/  include/  tests/  logs/  docs/

## How to Use
Short description of the menu options.

## Tests
How to run them and what they cover (concurrent migration, rollback,
invalid PID, 20 processes).

## Git Workflow
Create a branch per feature, open a pull request, one teammate reviews, then merge.
Never push directly to main.