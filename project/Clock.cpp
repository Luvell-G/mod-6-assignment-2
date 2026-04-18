#include "Clock.h"

Clock::Clock(int frameCount) : frames(frameCount), clockHand(0) {
}

bool Clock::hasFreeFrame() const {
    for (const auto& frame : frames) {
        if (!frame.valid) {
            return true;
        }
    }
    return false;
}

int Clock::getFreeFrameIndex() const {
    for (int i = 0; i < static_cast<int>(frames.size()); i++) {
        if (!frames[i].valid) {
            return i;
        }
    }
    return -1;
}

void Clock::loadIntoFrame(int frameIndex, int pid, int pageNum, bool isModified) {
    if (frameIndex < 0 || frameIndex >= static_cast<int>(frames.size())) {
        return;
    }

    frames[frameIndex].pid = pid;
    frames[frameIndex].pageNumber = pageNum;
    frames[frameIndex].referenced = true;
    frames[frameIndex].modified = isModified;
    frames[frameIndex].valid = true;
}

void Clock::markAccess(int frameIndex, bool isWrite) {
    if (frameIndex < 0 || frameIndex >= static_cast<int>(frames.size())) {
        return;
    }

    if (!frames[frameIndex].valid) {
        return;
    }

    frames[frameIndex].referenced = true;
    if (isWrite) {
        frames[frameIndex].modified = true;
    }
}

int Clock::evictAndReplace(int pid, int pageNum,
                           int& evictedPid,
                           int& evictedPage,
                           bool& evictedModified,
                           bool isModified) {
    int n = static_cast<int>(frames.size());

    // First pass: prefer R=0, M=0
    for (int scanned = 0; scanned < 2 * n; scanned++) {
        FrameEntry& current = frames[clockHand];

        if (!current.valid) {
            int freeIndex = static_cast<int>(clockHand);
            loadIntoFrame(freeIndex, pid, pageNum, isModified);
            clockHand = (clockHand + 1) % frames.size();
            evictedPid = -1;
            evictedPage = -1;
            evictedModified = false;
            return freeIndex;
        }

        if (!current.referenced && !current.modified) {
            evictedPid = current.pid;
            evictedPage = current.pageNumber;
            evictedModified = current.modified;

            int victimIndex = static_cast<int>(clockHand);
            loadIntoFrame(victimIndex, pid, pageNum, isModified);
            clockHand = (clockHand + 1) % frames.size();
            return victimIndex;
        }

        if (current.referenced) {
            current.referenced = false;
        }

        clockHand = (clockHand + 1) % frames.size();
    }

    // Second pass: accept R=0, M=1
    for (int scanned = 0; scanned < 2 * n; scanned++) {
        FrameEntry& current = frames[clockHand];

        if (!current.valid) {
            int freeIndex = static_cast<int>(clockHand);
            loadIntoFrame(freeIndex, pid, pageNum, isModified);
            clockHand = (clockHand + 1) % frames.size();
            evictedPid = -1;
            evictedPage = -1;
            evictedModified = false;
            return freeIndex;
        }

        if (!current.referenced) {
            evictedPid = current.pid;
            evictedPage = current.pageNumber;
            evictedModified = current.modified;

            int victimIndex = static_cast<int>(clockHand);
            loadIntoFrame(victimIndex, pid, pageNum, isModified);
            clockHand = (clockHand + 1) % frames.size();
            return victimIndex;
        }

        current.referenced = false;
        clockHand = (clockHand + 1) % frames.size();
    }

    // Fallback
    FrameEntry& current = frames[clockHand];
    evictedPid = current.pid;
    evictedPage = current.pageNumber;
    evictedModified = current.modified;

    int victimIndex = static_cast<int>(clockHand);
    loadIntoFrame(victimIndex, pid, pageNum, isModified);
    clockHand = (clockHand + 1) % frames.size();
    return victimIndex;
}

void Clock::printFrames() const {
    std::cout << "\n=== Clock Frame Table ===\n";
    for (int i = 0; i < static_cast<int>(frames.size()); i++) {
        const auto& f = frames[i];
        std::cout << "Frame " << i << ": ";
        if (!f.valid) {
            std::cout << "[FREE]\n";
        } else {
            std::cout << "PID=" << f.pid
                      << ", Page=" << f.pageNumber
                      << ", R=" << f.referenced
                      << ", M=" << f.modified
                      << "\n";
        }
    }
}