#pragma once
#include <flat_set>
#include <cassert>
#include <cstdint>

#include <MemStream.hpp>
#include <StringView.hpp>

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
    GetSrcPos(std::span<const char8_t> spnStreamData, intptr_t iCurPos) const {
        auto
            itBegin = this->setLines.begin(),
            itLine  = this->setLines.lower_bound(iCurPos);

        imp::StringView<char8_t>
            strvLn  = {
                spnStreamData.data() + *itLine,
                (size_t)(iCurPos - *itLine)
            };

        return {
            (intptr_t)this->setLines.size() - (itLine - itBegin),
            (intptr_t)strvLn.length() + 1
        };
    }

private:
    std::flat_set<intptr_t, std::greater<intptr_t>>
        setLines;
};