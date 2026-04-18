#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <map>
#include <queue>
#include <vector>
#include <string>
#include <set>
#include <utility>
#include "Process.h"
#include "CPU.h"

using ThreadRef = std::pair<int, int>;

enum class SchedulingPolicy {
    FCFS,
    RoundRobin,
    Priority,
    MLFQ
};

struct PatternStats {
    int accesses = 0;
    int tlbHits = 0;
    int tlbMisses = 0;
    int pageFaults = 0;
};

struct SchedulerMetrics {
    std::string name;
    int totalAccesses = 0;
    int tlbHits = 0;
    int tlbMisses = 0;
    int pageFaults = 0;
    int contextSwitches = 0;
    int threadSwitches = 0;
    double fairnessIndex = 0.0;
    std::map<std::string, PatternStats> patternStats;
};

class Scheduler {
private:
    SchedulingPolicy policy;
    std::map<int, Process> processes;

    std::queue<ThreadRef> fcfsQueue;
    std::queue<ThreadRef> rrQueue;
    std::vector<ThreadRef> priorityList;

    std::queue<ThreadRef> mlfqHigh;
    std::queue<ThreadRef> mlfqMid;
    std::queue<ThreadRef> mlfqLow;

    int rrQuantum;
    std::vector<int> mlfqQuantums;
    int agingThreshold;

    int pageSize;
    int tlbCapacity;
    std::vector<std::pair<int, int>> tlbEntries;
    size_t tlbPointer;
    std::set<std::tuple<int, int, unsigned int>> seenPages;

    int currentTime;
    int lastPid;
    int lastTid;

    std::map<ThreadRef, int> cpuPerThread;

    bool checkTLB(int pid, unsigned int pageNum);
    void insertTLB(int pid, unsigned int pageNum);
    void ageMLFQThreads();

    ThreadRef selectFCFS();
    ThreadRef selectRR();
    ThreadRef selectPriority();
    ThreadRef selectMLFQ();

    void requeueAfterRun(int pid, int tid);

public:
    Scheduler(SchedulingPolicy policy, int tlbSize);

    void addThread(int pid, int tid, int priority, int cpuBurst);
    void addMemoryAccess(int pid, int tid, unsigned int address, const std::string& pattern);

    bool hasRunnableThread() const;
    SchedulerMetrics run();
};

#endif