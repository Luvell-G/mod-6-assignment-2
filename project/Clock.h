#ifndef CLOCK_H
#define CLOCK_H

#include <vector>
#include <iostream>

struct FrameEntry {
    int pid;
    int pageNumber;
    bool referenced;
    bool modified;
    bool valid;

    FrameEntry()
        : pid(-1), pageNumber(-1), referenced(false), modified(false), valid(false) {}
};

class Clock {
private:
    std::vector<FrameEntry> frames;
    size_t clockHand;

public:
    Clock(int frameCount);

    bool hasFreeFrame() const;
    int getFreeFrameIndex() const;

    void loadIntoFrame(int frameIndex, int pid, int pageNum, bool isModified);
    void markAccess(int frameIndex, bool isWrite);

    int evictAndReplace(int pid, int pageNum,
                        int& evictedPid,
                        int& evictedPage,
                        bool& evictedModified,
                        bool isModified);

    void printFrames() const;
};

#endif