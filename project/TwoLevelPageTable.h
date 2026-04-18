#ifndef TWO_LEVEL_PAGE_TABLE_H
#define TWO_LEVEL_PAGE_TABLE_H

#include <map>
#include <set>
#include <utility>
#include <iostream>

class TwoLevelPageTable {
private:
    std::map<std::pair<int, int>, int> firstLevel;   // (pid, outer_page) -> exists
    std::map<std::pair<int, int>, int> secondLevel;  // (pid, pageNum) -> frame number
    std::set<std::pair<int, int>> memoryPages;       // (pid, pageNum)
    int pageCount;
    int secondLevelSize;

public:
    TwoLevelPageTable(int pageCount);

    bool isInMemory(int pid, int pageNum) const;
    int getFrame(int pid, int pageNum) const;
    void loadPage(int pid, int pageNum, int frameNum);
    void removePage(int pid, int pageNum);
    void printStats() const;
};

#endif