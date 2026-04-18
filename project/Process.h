#ifndef PROCESS_H
#define PROCESS_H

#include <map>
#include <vector>
#include <string>

struct MemoryRef {
    unsigned int address;
    std::string pattern;
};

struct ThreadInfo {
    int threadId;
    int priority;
    int cpuBurstRemaining;
    int totalCpuBurst;
    size_t accessIndex;
    bool finished;

    int queueLevel;   // for MLFQ
    int quantumUsed;  // for RR / MLFQ
    int waitTime;     // for aging / fairness

    std::vector<MemoryRef> memoryAccesses;

    ThreadInfo();
    ThreadInfo(int threadId, int priority, int cpuBurst);
};

class Process {
public:
    int pid;
    std::map<int, ThreadInfo> threads;

    Process();
    Process(int pid);

    void addThread(int threadId, int priority, int cpuBurst);
    void addMemoryAccess(int threadId, unsigned int address, const std::string& pattern);

    bool hasRunnableThreads() const;
    bool threadExists(int threadId) const;
    bool threadHasWork(int threadId) const;

    ThreadInfo& getThread(int threadId);
    const ThreadInfo& getThread(int threadId) const;

    MemoryRef nextAccess(int threadId);
    void tick(int threadId);
};

#endif