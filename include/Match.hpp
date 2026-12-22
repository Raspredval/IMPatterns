#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <cmath>
#include <cstdint>

#include "MemStream.hpp"
#include "StringView.hpp"


namespace imp {
    class Match {
    public:
        Match() :
            iBegin(-1),
            uLength(0),
            bGood(false) {}

        Match(intptr_t iBegin, size_t uLength, bool bGood = true) :
            iBegin(iBegin),
            uLength((uLength << 1) >> 1),
            bGood(bGood) {}

        Match(intptr_t iBegin, intptr_t iEnd, bool bGood = true) :
            Match(iBegin, (uintptr_t)std::abs(iEnd - iBegin), bGood) {}

        bool
        Good() const noexcept {
            return (bool)this->bGood;
        }

        size_t
        Length() const noexcept {
            return this->uLength;
        }

        intptr_t
        Begin() const noexcept {
            return this->iBegin;
        }

        intptr_t
        End() const noexcept {
            return this->iBegin + (intptr_t)this->uLength;
        }

        bool
        Empty() const noexcept {
            return this->Begin() == this->End();
        }

        void
        Toggle() noexcept {
            this->bGood = !this->bGood;
        }

        Match
        Inverse() const noexcept {
            Match m = *this;
            m.Toggle();
            return m;
        }

        friend Match
        operator+(const Match& mLhs, const Match& mRhs) noexcept {
            return { mLhs.Begin(), mRhs.End(), mLhs.Good() && mRhs.Good() };
        }

        Match&
        operator+=(const Match& m) noexcept {
            return *this = *this + m;
        }

        operator bool() const noexcept {
            return this->Good();
        }

        template<CharType T>
        StringView<typename MemStream<T>::data_type>
        GetStringView(MemStream<T>& stream) const noexcept {
            typename MemStream<T>::span_type
                spnData = stream.StreamData();
            return {
                spnData.data() + this->iBegin,
                this->uLength
            };
        }

    private:
        intptr_t
            iBegin;
        uintptr_t
            uLength : sizeof(uintptr_t) * 8 - 1,
            bGood   : 1;
    };
}