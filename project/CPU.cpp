#include "CPU.h"

CPU::CPU() : cyclesExecuted(0), contextSwitches(0), threadSwitches(0) {
}

void CPU::execute(Process& p, int threadId) {
    p.tick(threadId);
    cyclesExecuted++;
}

void CPU::incrementContextSwitch() {
    contextSwitches++;
}

void CPU::incrementThreadSwitch() {
    threadSwitches++;
}

int CPU::getCyclesExecuted() const {
    return cyclesExecuted;
}

int CPU::getContextSwitches() const {
    return contextSwitches;
}

int CPU::getThreadSwitches() const {
    return threadSwitches;
}