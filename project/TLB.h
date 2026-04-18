#ifndef TLB_H
#define TLB_H

#include <vector>
#include <iostream>

class TLBEntry {
public:
    int pid;
    int pageNumber;
    int frameNumber;
    int lastUsed;

    TLBEntry(int p, int pg, int fr, int lu)
        : pid(p), pageNumber(pg), frameNumber(fr), lastUsed(lu) {}
};

class TLB {
private:
    std::vector<TLBEntry> tlbEntries;
    int currentTime;
    int maxSize;

    int hits;
    int misses;

public:
    TLB(int size);

    bool lookup(int pid, int pageNumber, int& frameNumber);
    void insert(int pid, int pageNumber, int frameNumber);

    void printStats() const;

    int getHits() const;
    int getMisses() const;
    int getSize() const;
};

#endif