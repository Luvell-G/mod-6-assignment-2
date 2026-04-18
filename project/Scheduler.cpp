#include "Scheduler.h"
#include <algorithm>
#include <cmath>

Scheduler::Scheduler(SchedulingPolicy policy, int tlbSize)
    : policy(policy),
      rrQuantum(2),
      mlfqQuantums{2, 4, 8},
      agingThreshold(6),
      pageSize(256),
      tlbCapacity(tlbSize),
      tlbPointer(0),
      currentTime(0),
      lastPid(-1),
      lastTid(-1) {
}

void Scheduler::addThread(int pid, int tid, int priority, int cpuBurst) {
    if (processes.find(pid) == processes.end()) {
        processes[pid] = Process(pid);
    }

    processes[pid].addThread(tid, priority, cpuBurst);

    ThreadRef ref = {pid, tid};

    fcfsQueue.push(ref);
    rrQueue.push(ref);
    priorityList.push_back(ref);

    processes[pid].getThread(tid).queueLevel = 0;
    mlfqHigh.push(ref);
}

void Scheduler::addMemoryAccess(int pid, int tid, unsigned int address, const std::string& pattern) {
    processes[pid].addMemoryAccess(tid, address, pattern);
}

bool Scheduler::checkTLB(int pid, unsigned int pageNum) {
    for (const auto& entry : tlbEntries) {
        if (entry.first == pid && entry.second == static_cast<int>(pageNum)) {
            return true;
        }
    }
    return false;
}

void Scheduler::insertTLB(int pid, unsigned int pageNum) {
    if (tlbCapacity <= 0) return;

    if (tlbEntries.size() < static_cast<size_t>(tlbCapacity)) {
        tlbEntries.push_back({pid, static_cast<int>(pageNum)});
    } else {
        tlbEntries[tlbPointer] = {pid, static_cast<int>(pageNum)};
        tlbPointer = (tlbPointer + 1) % tlbEntries.size();
    }
}

bool Scheduler::hasRunnableThread() const {
    for (const auto& pPair : processes) {
        if (pPair.second.hasRunnableThreads()) {
            return true;
        }
    }
    return false;
}

ThreadRef Scheduler::selectFCFS() {
    while (!fcfsQueue.empty()) {
        ThreadRef ref = fcfsQueue.front();
        fcfsQueue.pop();
        if (processes.at(ref.first).threadHasWork(ref.second)) {
            return ref;
        }
    }
    return {-1, -1};
}

ThreadRef Scheduler::selectRR() {
    while (!rrQueue.empty()) {
        ThreadRef ref = rrQueue.front();
        rrQueue.pop();
        if (processes.at(ref.first).threadHasWork(ref.second)) {
            return ref;
        }
    }
    return {-1, -1};
}

ThreadRef Scheduler::selectPriority() {
    ThreadRef best = {-1, -1};
    int bestPriority = 1e9;

    for (const auto& ref : priorityList) {
        const Process& p = processes.at(ref.first);
        if (!p.threadHasWork(ref.second)) continue;

        int pri = p.getThread(ref.second).priority;
        if (pri < bestPriority) {
            bestPriority = pri;
            best = ref;
        }
    }

    return best;
}

void Scheduler::ageMLFQThreads() {
    for (auto& pPair : processes) {
        for (auto& tPair : pPair.second.threads) {
            ThreadInfo& t = tPair.second;
            if (t.finished) continue;
            if (pPair.first == lastPid && t.threadId == lastTid) continue;

            t.waitTime++;
            if (t.waitTime >= agingThreshold && t.queueLevel > 0) {
                t.queueLevel--;
                t.waitTime = 0;
                ThreadRef ref = {pPair.first, t.threadId};
                if (t.queueLevel == 0) mlfqHigh.push(ref);
                else if (t.queueLevel == 1) mlfqMid.push(ref);
            }
        }
    }
}

ThreadRef Scheduler::selectMLFQ() {
    ageMLFQThreads();

    while (!mlfqHigh.empty()) {
        ThreadRef ref = mlfqHigh.front();
        mlfqHigh.pop();
        if (processes.at(ref.first).threadHasWork(ref.second)) return ref;
    }
    while (!mlfqMid.empty()) {
        ThreadRef ref = mlfqMid.front();
        mlfqMid.pop();
        if (processes.at(ref.first).threadHasWork(ref.second)) return ref;
    }
    while (!mlfqLow.empty()) {
        ThreadRef ref = mlfqLow.front();
        mlfqLow.pop();
        if (processes.at(ref.first).threadHasWork(ref.second)) return ref;
    }

    return {-1, -1};
}

void Scheduler::requeueAfterRun(int pid, int tid) {
    if (!processes.at(pid).threadHasWork(tid)) return;

    ThreadRef ref = {pid, tid};

    if (policy == SchedulingPolicy::RoundRobin) {
        rrQueue.push(ref);
    } else if (policy == SchedulingPolicy::MLFQ) {
        ThreadInfo& t = processes[pid].getThread(tid);
        int allowed = mlfqQuantums[t.queueLevel];
        if (t.quantumUsed >= allowed) {
            if (t.queueLevel < 2) t.queueLevel++;
            t.quantumUsed = 0;
        }

        if (t.queueLevel == 0) mlfqHigh.push(ref);
        else if (t.queueLevel == 1) mlfqMid.push(ref);
        else mlfqLow.push(ref);
    }
}

SchedulerMetrics Scheduler::run() {
    SchedulerMetrics metrics;
    CPU cpu;

    if (policy == SchedulingPolicy::FCFS) metrics.name = "FCFS";
    else if (policy == SchedulingPolicy::RoundRobin) metrics.name = "Round Robin";
    else if (policy == SchedulingPolicy::Priority) metrics.name = "Priority";
    else metrics.name = "MLFQ";

    while (hasRunnableThread()) {
        ThreadRef ref;

        if (policy == SchedulingPolicy::FCFS) ref = selectFCFS();
        else if (policy == SchedulingPolicy::RoundRobin) ref = selectRR();
        else if (policy == SchedulingPolicy::Priority) ref = selectPriority();
        else ref = selectMLFQ();

        if (ref.first == -1) break;

        int pid = ref.first;
        int tid = ref.second;

        Process& proc = processes[pid];
        ThreadInfo& thread = proc.getThread(tid);

        if (lastPid != -1 && lastPid != pid) cpu.incrementContextSwitch();
        if (lastTid != -1 && lastTid != tid) cpu.incrementThreadSwitch();

        int slice = 1;
        if (policy == SchedulingPolicy::FCFS) slice = thread.cpuBurstRemaining;
        else if (policy == SchedulingPolicy::RoundRobin) slice = std::min(rrQuantum, thread.cpuBurstRemaining);
        else if (policy == SchedulingPolicy::Priority) slice = 1;
        else slice = std::min(mlfqQuantums[thread.queueLevel] - thread.quantumUsed, thread.cpuBurstRemaining);

        for (int i = 0; i < slice && proc.threadHasWork(tid); i++) {
            if (thread.accessIndex < thread.memoryAccesses.size()) {
                MemoryRef mem = proc.nextAccess(tid);
                unsigned int pageNum = mem.address / pageSize;

                metrics.totalAccesses++;
                metrics.patternStats[mem.pattern].accesses++;

                auto key = std::make_tuple(pid, tid, pageNum);
                if (seenPages.find(key) == seenPages.end()) {
                    seenPages.insert(key);
                    metrics.pageFaults++;
                    metrics.tlbMisses++;
                    metrics.patternStats[mem.pattern].pageFaults++;
                    metrics.patternStats[mem.pattern].tlbMisses++;
                    insertTLB(pid, pageNum);
                } else {
                    if (checkTLB(pid, pageNum)) {
                        metrics.tlbHits++;
                        metrics.patternStats[mem.pattern].tlbHits++;
                    } else {
                        metrics.tlbMisses++;
                        metrics.patternStats[mem.pattern].tlbMisses++;
                        insertTLB(pid, pageNum);
                    }
                }
            }

            cpu.execute(proc, tid);
            cpuPerThread[{pid, tid}]++;
            currentTime++;
            thread.waitTime = 0;
        }

        requeueAfterRun(pid, tid);
        lastPid = pid;
        lastTid = tid;
    }

    metrics.contextSwitches = cpu.getContextSwitches();
    metrics.threadSwitches = cpu.getThreadSwitches();

    // Jain fairness index on CPU allocation
    double sum = 0.0;
    double sumSq = 0.0;
    int n = 0;
    for (const auto& pair : cpuPerThread) {
        double x = static_cast<double>(pair.second);
        sum += x;
        sumSq += x * x;
        n++;
    }
    if (n > 0 && sumSq > 0.0) {
        metrics.fairnessIndex = (sum * sum) / (n * sumSq);
    }

    return metrics;
}