# Aryan — Migration Logging, History, and Reporting

## 1. Purpose

This module records completed migration results, maintains a history for the current program run, writes durable log entries, and displays a final summary. It consumes the existing `MigrationResult` structure; it does not perform migrations or manage migration threads.

## 2. Integration with the existing project

The existing `Synchronization::getResult()` method supplies completed `MigrationResult` objects to the result-processing loop in `src/main.cpp`. The reporting module is called only after that method returns a result.

```text
MigrationManager -> Synchronization result queue -> main.cpp -> MigrationReporter
                                                               |             |
                                                               v             v
                                                        MigrationHistory   Logger
                                                               |          logs/migration.log
                                                               v
                                                        Final summary
```

No changes are made to `MigrationManager`, `Synchronization`, `MigrationRequest`, or `MigrationResult`.

## 3. Files and responsibilities

| File | Responsibility |
|---|---|
| `MigrationEvent.h` | Associates a `MigrationResult` with the time it was received and provides readable status names. |
| `Logger.h/.cpp` | Appends timestamped migration entries to the log file and protects writes with a mutex. |
| `MigrationHistory.h/.cpp` | Stores events in memory and calculates total, successful, and failed counts. |
| `MigrationReporter.h/.cpp` | Coordinates history and logging, displays each result, provides a history view, and prints the final summary. |
| `aryan_reporting_test.cpp` | Tests result recording, status display, summary counts, and log-file output. |

## 4. Log format

Each completed result produces one line in `logs/migration.log`:

```text
YYYY-MM-DD HH:MM:SS.mmm | STATUS | PID=... | SOURCE=... | DESTINATION=... | MESSAGE=...
```

The logger opens the file in append mode, preserving entries from earlier runs. If a log write fails, the result remains in memory and is displayed with a warning.

## 5. History and summary

`MigrationHistory` keeps a thread-safe in-memory collection of timestamped events. Its summary classifies `MigrationStatus::Success` as successful and all other defined statuses as failed. The application menu includes a migration-history view. The history lasts for the current application run; the append-only log file is the persistent record.

## 6. Build and test

```bash
cmake -S . -B build
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

The test checks that one successful and one failed result are stored, displayed in the history, summarized, displayed with their specific statuses, and written as two log lines.

## 7. Scope boundaries

- This module does not create or schedule migration requests.
- It does not change synchronization queues, worker threads, locks, or shutdown behavior.
- It does not duplicate migration validation, checkpointing, restoration, or rollback.
- It consumes the existing `MigrationResult` interface at the existing result-consumption point in `main.cpp`.
