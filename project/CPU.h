#ifndef CPU_H
#define CPU_H

#include "Process.h"

class CPU {
private:
    int cyclesExecuted;
    int contextSwitches;
    int threadSwitches;

public:
    CPU();

    void execute(Process& p, int threadId);
    void incrementContextSwitch();
    void incrementThreadSwitch();

    int getCyclesExecuted() const;
    int getContextSwitches() const;
    int getThreadSwitches() const;
};

#endif