#include "TwoLevelPageTable.h"

TwoLevelPageTable::TwoLevelPageTable(int pageCount)
    : pageCount(pageCount), secondLevelSize(16) {
}

bool TwoLevelPageTable::isInMemory(int pid, int pageNum) const {
    return memoryPages.find({pid, pageNum}) != memoryPages.end();
}

int TwoLevelPageTable::getFrame(int pid, int pageNum) const {
    auto it = secondLevel.find({pid, pageNum});
    if (it != secondLevel.end()) {
        return it->second;
    }
    return -1;
}

void TwoLevelPageTable::loadPage(int pid, int pageNum, int frameNum) {
    int outerPage = pageNum / secondLevelSize;

    firstLevel[{pid, outerPage}] = 1;
    secondLevel[{pid, pageNum}] = frameNum;
    memoryPages.insert({pid, pageNum});
}

void TwoLevelPageTable::removePage(int pid, int pageNum) {
    memoryPages.erase({pid, pageNum});
    secondLevel.erase({pid, pageNum});
}

void TwoLevelPageTable::printStats() const {
    std::cout << "\n=== Two-Level Page Table Stats ===\n";
    std::cout << "First-level entries: " << firstLevel.size() << "\n";
    std::cout << "Second-level mappings: " << secondLevel.size() << "\n";
    std::cout << "Pages in memory: " << memoryPages.size() << "\n";
}