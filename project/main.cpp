#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include "Scheduler.h"

struct InputRow {
    int pid;
    int tid;
    int priority;
    int cpuBurst;
    std::string pattern;
    std::vector<unsigned int> addresses;
};

static std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

static void loadWorkload(const std::vector<InputRow>& rows, Scheduler& scheduler) {
    for (const auto& row : rows) {
        scheduler.addThread(row.pid, row.tid, row.priority, row.cpuBurst);
        for (unsigned int addr : row.addresses) {
            scheduler.addMemoryAccess(row.pid, row.tid, addr, row.pattern);
        }
    }
}

static void printOne(const SchedulerMetrics& m) {
    std::cout << "\nPolicy: " << m.name << "\n";
    std::cout << "  Total accesses: " << m.totalAccesses << "\n";
    std::cout << "  TLB hits: " << m.tlbHits << "\n";
    std::cout << "  TLB misses: " << m.tlbMisses << "\n";
    std::cout << "  Page faults: " << m.pageFaults << "\n";
    std::cout << "  Context switches: " << m.contextSwitches << "\n";
    std::cout << "  Thread switches: " << m.threadSwitches << "\n";
    std::cout << std::fixed << std::setprecision(2);

    double hitRate = (m.totalAccesses > 0) ? (100.0 * m.tlbHits / m.totalAccesses) : 0.0;
    double pfRate = (m.totalAccesses > 0) ? (100.0 * m.pageFaults / m.totalAccesses) : 0.0;

    std::cout << "  TLB hit rate: " << hitRate << "%\n";
    std::cout << "  Page fault rate: " << pfRate << "%\n";
    std::cout << "  Fairness index: " << m.fairnessIndex << "\n";
}

static void printPatternSection(const SchedulerMetrics& m) {
    std::cout << "\nPattern details for " << m.name << ":\n";
    for (const auto& pair : m.patternStats) {
        const auto& s = pair.second;
        double hitRate = (s.accesses > 0) ? (100.0 * s.tlbHits / s.accesses) : 0.0;
        double pfRate = (s.accesses > 0) ? (100.0 * s.pageFaults / s.accesses) : 0.0;

        std::cout << "  " << pair.first
                  << " | accesses=" << s.accesses
                  << " | TLB hit rate=" << std::fixed << std::setprecision(2) << hitRate << "%"
                  << " | page fault rate=" << pfRate << "%\n";
    }
}

int main(int argc, char* argv[]) {
    std::cout << "=== Task 8: Extended Analysis ===\n\n";

    const std::string INPUT_FILE = "input/analysis_trace.txt";
    int tlbSize = 4;

    if (argc >= 2) {
        tlbSize = std::stoi(argv[1]);
        if (tlbSize < 0) {
            std::cerr << "TLB size cannot be negative.\n";
            return 1;
        }
    }

    std::ifstream infile(INPUT_FILE);
    if (!infile.is_open()) {
        std::cerr << "Error: Could not open " << INPUT_FILE << "\n";
        std::cerr << "Use format: pid tid priority cpuBurst pattern addr1 addr2 ...\n";
        return 1;
    }

    std::vector<InputRow> rows;
    std::string line;

    while (std::getline(infile, line)) {
        std::string cleaned = trim(line);
        if (cleaned.empty()) continue;
        if (cleaned[0] == '#') continue;

        std::istringstream iss(cleaned);
        InputRow row;

        if (!(iss >> row.pid >> row.tid >> row.priority >> row.cpuBurst >> row.pattern)) {
            continue;
        }

        std::string addrStr;
        while (iss >> addrStr) {
            row.addresses.push_back(std::stoul(addrStr, nullptr, 16));
        }

        rows.push_back(row);
    }

    infile.close();

    Scheduler fcfs(SchedulingPolicy::FCFS, tlbSize);
    Scheduler rr(SchedulingPolicy::RoundRobin, tlbSize);
    Scheduler pri(SchedulingPolicy::Priority, tlbSize);
    Scheduler mlfq(SchedulingPolicy::MLFQ, tlbSize);

    loadWorkload(rows, fcfs);
    loadWorkload(rows, rr);
    loadWorkload(rows, pri);
    loadWorkload(rows, mlfq);

    SchedulerMetrics m1 = fcfs.run();
    SchedulerMetrics m2 = rr.run();
    SchedulerMetrics m3 = pri.run();
    SchedulerMetrics m4 = mlfq.run();

    std::cout << "Compared policies with TLB size = " << tlbSize << "\n";

    printOne(m1);
    printOne(m2);
    printOne(m3);
    printOne(m4);

    printPatternSection(m1);
    printPatternSection(m2);
    printPatternSection(m3);
    printPatternSection(m4);

    std::cout << "\n=== Detailed Analysis ===\n";
    std::cout << "1. FCFS usually has fewer context switches because threads run longer before giving up the CPU.\n";
    std::cout << "   That can reduce overhead, but fairness is usually worse because short threads may wait behind long ones.\n\n";

    std::cout << "2. Round Robin usually increases context and thread switches because it preempts after a fixed quantum.\n";
    std::cout << "   That often improves fairness, but the extra switching adds overhead.\n\n";

    std::cout << "3. Priority scheduling favors high-priority threads, which can improve response time for important work.\n";
    std::cout << "   But fairness may drop if lower-priority threads wait too long.\n\n";

    std::cout << "4. MLFQ tries to balance responsiveness and fairness by moving threads between queues.\n";
    std::cout << "   Interactive or short threads stay high, while CPU-heavy threads move lower, and aging helps prevent starvation.\n\n";

    std::cout << "5. Memory access pattern matters:\n";
    std::cout << "   - Localized accesses usually give the best TLB hit rate and fewer page faults.\n";
    std::cout << "   - Random accesses usually perform worst because they reduce locality.\n";
    std::cout << "   - Sequential accesses often improve after initial compulsory misses.\n\n";

    std::cout << "6. TLB size matters too:\n";
    std::cout << "   - A larger TLB usually improves hit rate because more page translations stay cached.\n";
    std::cout << "   - A smaller TLB usually causes more misses, especially for random or large working-set patterns.\n";
    std::cout << "   - Localized patterns benefit quickly even from modest TLB sizes because they reuse a small set of pages.\n";

    return 0;
}