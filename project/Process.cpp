#include "Process.h"
#include <stdexcept>

ThreadInfo::ThreadInfo()
    : threadId(-1),
      priority(0),
      cpuBurstRemaining(0),
      totalCpuBurst(0),
      accessIndex(0),
      finished(false),
      queueLevel(0),
      quantumUsed(0),
      waitTime(0) {
}

ThreadInfo::ThreadInfo(int threadId, int priority, int cpuBurst)
    : threadId(threadId),
      priority(priority),
      cpuBurstRemaining(cpuBurst),
      totalCpuBurst(cpuBurst),
      accessIndex(0),
      finished(false),
      queueLevel(0),
      quantumUsed(0),
      waitTime(0) {
}

Process::Process() : pid(-1) {
}

Process::Process(int pid) : pid(pid) {
}

void Process::addThread(int threadId, int priority, int cpuBurst) {
    threads[threadId] = ThreadInfo(threadId, priority, cpuBurst);
}

void Process::addMemoryAccess(int threadId, unsigned int address, const std::string& pattern) {
    if (!threadExists(threadId)) {
        throw std::runtime_error("Thread does not exist in addMemoryAccess()");
    }
    threads[threadId].memoryAccesses.push_back({address, pattern});
}

bool Process::hasRunnableThreads() const {
    for (const auto& pair : threads) {
        const ThreadInfo& t = pair.second;
        if (!t.finished && t.cpuBurstRemaining > 0) {
            return true;
        }
    }
    return false;
}

bool Process::threadExists(int threadId) const {
    return threads.find(threadId) != threads.end();
}

bool Process::threadHasWork(int threadId) const {
    auto it = threads.find(threadId);
    if (it == threads.end()) return false;
    const ThreadInfo& t = it->second;
    return !t.finished && t.cpuBurstRemaining > 0;
}

ThreadInfo& Process::getThread(int threadId) {
    return threads.at(threadId);
}

const ThreadInfo& Process::getThread(int threadId) const {
    return threads.at(threadId);
}

MemoryRef Process::nextAccess(int threadId) {
    ThreadInfo& t = threads.at(threadId);
    if (t.accessIndex < t.memoryAccesses.size()) {
        return t.memoryAccesses[t.accessIndex++];
    }
    return {0, "none"};
}

void Process::tick(int threadId) {
    ThreadInfo& t = threads.at(threadId);
    if (t.cpuBurstRemaining > 0) {
        t.cpuBurstRemaining--;
        t.quantumUsed++;
        if (t.cpuBurstRemaining == 0) {
            t.finished = true;
        }
    }
}