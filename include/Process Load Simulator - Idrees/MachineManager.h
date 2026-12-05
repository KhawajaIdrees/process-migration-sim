#pragma once
#include <string>
#include "Process Load Simulator - Idrees/Machine.h"
using namespace std;

const int MAX_MACHINES = 10;

class MachineManager {
public:
    MachineManager();
    ~MachineManager();
    int addMachine(string name, int memCapacityMB);   // returns the new machine ID (1, 2, 3...)
    Machine* getMachine(int id);                      // NULL if the ID is invalid
    int count();
    void showLoad();                                  // prints CPU, memory, and total load per machine
private:
    Machine* machines[MAX_MACHINES];
    int machineCount;
};