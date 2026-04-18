#include "TLB.h"

TLB::TLB(int size)
    : currentTime(0), maxSize(size), hits(0), misses(0) {
}

bool TLB::lookup(int pid, int pageNumber, int& frameNumber) {
    currentTime++;

    for (auto& entry : tlbEntries) {
        if (entry.pid == pid && entry.pageNumber == pageNumber) {
            entry.lastUsed = currentTime;
            frameNumber = entry.frameNumber;
            hits++;
            return true;
        }
    }

    misses++;
    return false;
}

void TLB::insert(int pid, int pageNumber, int frameNumber) {
    currentTime++;

    // If already present, update it instead of duplicating it
    for (auto& entry : tlbEntries) {
        if (entry.pid == pid && entry.pageNumber == pageNumber) {
            entry.frameNumber = frameNumber;
            entry.lastUsed = currentTime;
            return;
        }
    }

    // If space available, just add new entry
    if ((int)tlbEntries.size() < maxSize) {
        tlbEntries.emplace_back(pid, pageNumber, frameNumber, currentTime);
        return;
    }

    // If TLB size is zero, do nothing
    if (maxSize == 0) {
        return;
    }

    // LRU eviction: replace least recently used entry
    int lruIndex = 0;
    for (int i = 1; i < (int)tlbEntries.size(); i++) {
        if (tlbEntries[i].lastUsed < tlbEntries[lruIndex].lastUsed) {
            lruIndex = i;
        }
    }

    tlbEntries[lruIndex] = TLBEntry(pid, pageNumber, frameNumber, currentTime);
}

void TLB::printStats() const {
    int total = hits + misses;

    std::cout << "\n=== TLB Stats ===\n";
    std::cout << "TLB size: " << maxSize << "\n";
    std::cout << "Hits: " << hits << "\n";
    std::cout << "Misses: " << misses << "\n";

    if (total > 0) {
        double hitRate = static_cast<double>(hits) / total;
        double missRate = static_cast<double>(misses) / total;

        std::cout << "Hit rate: " << (hitRate * 100.0) << "%\n";
        std::cout << "Miss rate: " << (missRate * 100.0) << "%\n";
    } else {
        std::cout << "Hit rate: 0%\n";
        std::cout << "Miss rate: 0%\n";
    }
}

int TLB::getHits() const {
    return hits;
}

int TLB::getMisses() const {
    return misses;
}

int TLB::getSize() const {
    return maxSize;
}