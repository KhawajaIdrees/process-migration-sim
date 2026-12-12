#include <iostream>
#include <iomanip>
#include <limits>
#include "Process Load Simulator - Idrees/MachineManager.h"
#include "Process Load Simulator - Idrees/ProcessManager.h"
#include "Process Migration Recommender - Nishaat/Monitor.h"
#include "Process Migration Recommender - Nishaat/Scheduler.h"
#include "Process Migration Engine - Humza/MigrationManager.h"
#include "Process Migration Engine - Humza/Synchronization.h"
#include "Process Migration Reporting - Aryan/Logger.h"
#include "Process Migration Reporting - Aryan/MigrationHistory.h"
#include "Process Migration Reporting - Aryan/MigrationReporter.h"
using namespace std;

int main() {
    MachineManager mm;
    mm.addMachine("Machine-1", 1024);
    mm.addMachine("Machine-2", 1024);
    mm.addMachine("Machine-3", 1024);
    ProcessManager pm(mm);
    Monitor monitor(mm, 80.0);

    MigrationManager migrationManager(mm);
    Synchronization synchronization(migrationManager);

    Scheduler scheduler(mm, synchronization, 80.0);

    synchronization.start();
    monitor.start();
    scheduler.start();

    Logger migrationLogger;
    MigrationHistory migrationHistory;
    MigrationReporter migrationReporter(migrationLogger, migrationHistory);

    auto showMigrationResults = [&]() {
        MigrationResult result;
        bool displayed = false;

        while (synchronization.getResult(result)) {
            displayed = true;
            migrationReporter.report(result, cout);
        }

        return displayed;
    };
    int choice = -1;
    while (choice != 0) {
        monitor.showIfDue();
        scheduler.showRecommendationIfDue();
        showMigrationResults();
        cout << "\n===== Process Migration System =====\n";
        cout << "1. Create process\n";
        cout << "2. View processes of one machine\n";
        cout << "3. View all processes\n";
        cout << "4. Delete process\n";
        cout << "5. Show machine load\n";
        cout << "6. Manual migration\n";
        cout << "7. View migration history\n";
        cout << "0. Exit\n";
        cout << "Choice: ";
        if (!(cin >> choice)) {
            if (cin.eof()) {
                cout << "\nInput closed. Exiting.\n";
                break;
            }

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter a number.\n";
            continue;
        }
        if (choice == 1) {
            int machineId, memMB;
            double cpu;
            cout << "Enter: machineID cpu% memoryMB (example: 1 45 120) -> ";
            cin >> machineId >> cpu >> memMB;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Invalid input.\n";
                continue;
            }
            ProcessCreationResult result =
                pm.createProcess(machineId, cpu, memMB);
            if (result.status == ProcessCreationStatus::Created) {
                cout << "Process created with PID " << result.pid << "\n";
                if (result.existingCpuLoad + cpu >= 100.0) {
                    Machine *machine = mm.getMachine(machineId);
                    cout << fixed << setprecision(1)
                         << machine->name << " CPU load is now 100%. "
                         << "Add the next process to another machine.\n";
                }
            }
            else if (result.status == ProcessCreationStatus::CpuLimitExceeded) {
                Machine *machine = mm.getMachine(machineId);
                cout << fixed << setprecision(1)
                     << "Cannot add process to " << machine->name
                     << ": it already uses " << result.existingCpuLoad
                     << "% CPU. Adding " << cpu
                     << "% would exceed the 100% limit.\n";
            }
            else if (result.status == ProcessCreationStatus::AllocationFailed) {
                cout << "Failed: insufficient system memory to allocate process pages.\n";
            }
            else {

                cout << "Failed: invalid machine or values, insufficient memory, or process table full.\n";
            }
        }
        else if (choice == 2) {
            int machineId;
            cout << "Machine ID: ";
            cin >> machineId;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Invalid input.\n";
                continue;
            }
            pm.viewProcesses(machineId);
        }
        else if (choice == 3) {
            pm.viewAll();
        }
        else if (choice == 4) {
            int pid;
            cout << "PID to delete: ";
            cin >> pid;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Invalid input.\n";
                continue;
            }
            int r = pm.deleteProcess(pid);
            if (r == 1)
                cout << "Process deleted.\n";
            else if (r == 0)
                cout << "PID not found.\n";
            else
                cout << "Cannot delete: process is being migrated.\n";
        }
        else if (choice == 5) {
            mm.showLoad();
        }
        else if (choice == 7) {
            migrationReporter.printHistory(cout);
        }
        else if (choice == 6) {
            int pid, destination;
            cout << "Enter PID: ";
            cin >> pid;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Invalid PID.\n";
                continue;
            }
            cout << "Enter destination machine ID: ";
            cin >> destination;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Invalid destination.\n";
                continue;
            }
            scheduler.manualMigration(pid, destination);
        }
        else if (choice != 0) {
            cout << "Invalid choice.\n";
        }
    }
    scheduler.stop();
    monitor.stop();

    // Finish queued migrations and display their results.
    synchronization.stop();
    showMigrationResults();
    migrationReporter.printSummary(cout);

    cout << "Goodbye.\n";
    return 0;
}