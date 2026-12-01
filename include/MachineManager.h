#pragma once
#include <string>
#include "Machine.h"
using namespace std;

const int MAX_MACHINES = 10;

class MachineManager {
public:
    MachineManager();
    ~MachineManager();
    int addMachine(string name, int memCapacityMB);   // returns the new machine ID (1, 2, 3...)
    Machine* getMachine(int id);                      // NULL if the ID is invalid
    int count();
    void showLoad();                                  // prints CPU and memory of each machine
private:
    Machine* machines[MAX_MACHINES];
    int machineCount;
};