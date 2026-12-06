#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <mutex>
#include "Process Load Simulator - Idrees/MachineManager.h"
#include "Process Load Simulator - Idrees/ProcessManager.h"
#include "Process Migration Recommender - Nishaat/Monitor.h"
#include "Process Migration Recommender - Nishaat/Scheduler.h"
using namespace std;

int main() {
    MachineManager mm;
    mm.addMachine("Machine-1", 1024);
    mm.addMachine("Machine-2", 1024);
    mm.addMachine("Machine-3", 1024);
    ProcessManager pm(mm);
    Monitor monitor(mm, 80.0);
    Scheduler scheduler(mm, 80.0);
    monitor.start();
    scheduler.start();
    int choice = -1;
    while (choice != 0) {
        monitor.showIfDue();
        scheduler.showRecommendationIfDue();
        cout << "\n===== Process Migration System =====\n";
        cout << "1. Create process\n";
        cout << "2. View processes of one machine\n";
        cout << "3. View all processes\n";
        cout << "4. Delete process\n";
        cout << "5. Show machine load\n";
        cout << "6. Manual migration\n";
        cout << "0. Exit\n";
        cout << "Choice: ";
        int inputChoice = -1;
        bool inputFinished = false;
        mutex inputLock;
        thread inputThread([&]() {
            cin >> inputChoice;
            lock_guard<mutex> lock(inputLock);
            inputFinished = true;
        });
        while (true) {
            {
                lock_guard<mutex> lock(inputLock);
                if (inputFinished)
                    break;
            }
            bool updated = false;
            if (monitor.showIfDue())
                updated = true;
            if (scheduler.showRecommendationIfDue())
                updated = true;
            if (updated) {
                cout << "\n===== Process Migration System =====\n";
                cout << "1. Create process\n";
                cout << "2. View processes of one machine\n";
                cout << "3. View all processes\n";
                cout << "4. Delete process\n";
                cout << "5. Show machine load\n";
                cout << "6. Manual migration\n";
                cout << "0. Exit\n";
                cout << "Choice: " << flush;
            }
            this_thread::sleep_for(chrono::milliseconds(100));
        }
        inputThread.join();
        choice = inputChoice;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Please enter a number.\n";
            choice = -1;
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
    cout << "Goodbye.\n";
    return 0;
}
