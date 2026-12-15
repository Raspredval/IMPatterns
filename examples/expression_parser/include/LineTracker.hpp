#pragma once
#include <flat_set>
#include <cassert>
#include <cstdint>

struct SrcPos {
    intptr_t
        iLn, iCol;
};

class LineTracker {
public:
    LineTracker() :
        setLines{0} {}

    void
    InsertLine(intptr_t iStreamPos) {
        this->setLines.insert(iStreamPos);
    }

    SrcPos
    GetSrcPos(intptr_t iStreamPos) const {
        auto
            itBegin = this->setLines.begin(),
            itLine  = this->setLines.lower_bound(iStreamPos);

        return {
            (intptr_t)this->setLines.size() - (itLine - itBegin),
            (iStreamPos - *itLine) + 1
        };
    }

private:
    std::flat_set<intptr_t, std::greater<intptr_t>>
        setLines;
};