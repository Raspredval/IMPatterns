#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <algorithm>
#include <cstdint>
#include <vector>
#include <array>

#include "FixedString.hpp"


namespace imp {
    namespace __impl {
        template<size_t N>
        struct SortedU32FixedString :
            public FixedString<char32_t, N>
        {
            consteval SortedU32FixedString(const char32_t (&szData)[N]) :
                FixedString<char32_t, N>(szData)
            {
                std::sort(
                    this->arrData.begin(),
                    this->arrData.end() - 1);
            }
        };

        struct CharRange {
            char32_t
                cBegin, cEnd;

            constexpr bool
            operator<(CharRange r) const noexcept {
                return this->cBegin < r.cBegin;
            }

            constexpr bool
            operator>(CharRange r) const noexcept {
                return this->cBegin > r.cBegin;
            }
        };

        struct SetData {
            std::vector<CharRange>
                vecUnicode  = {};
            std::array<uint64_t, 2>
                arrAscii    = {0, 0};
        };

        template<SortedU32FixedString strSet>
        inline consteval SetData
        makeSetData() noexcept {
            SetData
                set_data    = {};

            for (char32_t c : strSet) {
                if (c < 128) {
                    set_data.arrAscii[(uint64_t)c >> 6] |=
                        ((uint64_t)1 << ((uint64_t)c & 63));
                }
                else {
                    auto
                        it  = std::ranges::lower_bound(
                                set_data.vecUnicode, CharRange{c, c}, std::greater{});
                    if (it != set_data.vecUnicode.end()) {
                        if (c == it->cEnd) {
                            it->cEnd++;
                        }
                        else if (c > it->cEnd) {
                            set_data.vecUnicode.insert(
                                it, CharRange{c, c + 1});
                        }
                    }
                    else if (c) {
                        set_data.vecUnicode.insert(
                            it, CharRange{c, c + 1});
                    }
                }
            }

            return set_data;
        }

        template<SortedU32FixedString strSet>
        inline consteval size_t
        countSetData() noexcept {
            SetData
                set_data    = makeSetData<strSet>();
            return set_data.vecUnicode.size();
        }

        template<size_t Lhs, size_t Rhs>
        inline consteval auto
        concatStrings(const SortedU32FixedString<Lhs>& lhs, const SortedU32FixedString<Rhs>& rhs) noexcept {
            static constexpr size_t
                N           = lhs.size() + rhs.size() + 1;
            char32_t
                lpData[N]   = {};

            size_t
                uCurPos     = 0;
            for (size_t i = 0; i != lhs.size(); ++i) {
                lpData[uCurPos++] = lhs[i];
            }

            for (size_t i = 0; i != rhs.size(); ++i) {
                lpData[uCurPos++] = rhs[i];
            }

            lpData[uCurPos] = U'\0';
            return SortedU32FixedString<N>{ lpData };
        }
    }

    template<__impl::SortedU32FixedString strSet>
    struct CharSet {
        consteval CharSet() {
            constexpr size_t
                uRangeCount = __impl::countSetData<strSet>();
            __impl::SetData
                set_data    = __impl::makeSetData<strSet>();

            for (size_t i = 0; i != uRangeCount; i++) {
                this->arrUnicode[i] = set_data.vecUnicode[i];
            }

            for (size_t i = 0; i != 2; ++i) {
                this->arrAscii[i]   = set_data.arrAscii[i];
            }
        }

        constexpr bool
        contains(char c) const noexcept {
            return (bool)(
                this->arrAscii[(uint64_t)c >> 6] &
                (((uint64_t)1 << ((uint64_t)c & 63)))
            );
        }

        constexpr bool
        contains(char32_t c) const noexcept {
            if (c < 128) {
                return this->contains((char)c);
            } else {
                auto
                    it  = std::ranges::lower_bound(
                            this->arrUnicode, __impl::CharRange{c, c}, std::greater{});
                return it != this->arrUnicode.end() && c < it->cEnd;
            }
        }

        static constexpr size_t
        size() noexcept {
            return __impl::countSetData<strSet>();
        }

        template<__impl::SortedU32FixedString strRhs>
        consteval auto
        operator+(const CharSet<strRhs>&) const noexcept {
            static constexpr auto
                strConcat   = __impl::concatStrings(strSet, strRhs);
            return CharSet<strConcat>{};
        }

        std::array<uint64_t, 2>
            arrAscii;
        std::array<__impl::CharRange, size()>
            arrUnicode;
    };

    inline constexpr CharSet
    Digit       = CharSet<U"0123456789">{};

    inline constexpr CharSet
    HexDigit    = Digit + CharSet<U"abcdefABCDEF">{};

    inline constexpr CharSet
    OctDigit    = CharSet<U"01234567">{};

    inline constexpr CharSet
    BinDigit    = CharSet<U"01">{};

    namespace lang {
        namespace en {
            inline constexpr CharSet
            Uppercase   = CharSet<U"ABCDEFGHIJKLMNOPQRSTUVWXYZ">{};

            inline constexpr CharSet
            Lowercase   = CharSet<U"abcdefghijklmnopqrstuvwxyz">{};

            inline constexpr CharSet
            Alpha       = Uppercase + Lowercase;
        }

        namespace ru {
            inline constexpr CharSet
            Uppercase   = CharSet<U"АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ">{};

            inline constexpr CharSet
            Lowercase   = CharSet<U"абвгдеёжзийклмнопрстуфхцчшщъыьэюя">{};

            inline constexpr CharSet
            Alpha       = Uppercase + Lowercase;
        }

        // TODO: more languages
    }

    inline constexpr const auto&
    Uppercase   = lang::en::Uppercase;

    inline constexpr const auto&
    Lowercase   = lang::en::Lowercase;

    inline constexpr const auto&
    Alpha       = lang::en::Alpha;

    inline constexpr CharSet
    Alnum       = Alpha + Digit;

    inline constexpr CharSet
    Space       = CharSet<U" \t\v\r\f">{};

    inline constexpr CharSet
    LineBreak   = CharSet<U"\n">{};
}