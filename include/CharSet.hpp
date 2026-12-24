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
            operator<(const CharRange& obj) const noexcept {
                return this->cBegin < obj.cBegin;
            }

            constexpr bool
            operator>(const CharRange& obj) const noexcept {
                return this->cBegin > obj.cBegin;
            }
        };

        struct SetData {
            std::vector<CharRange>
                vecUnicode  = {};
            std::array<uint64_t, 2>
                arrAscii    = {0, 0};
        };

        consteval void
        filterRanges(SetData& dt) noexcept {
            std::ranges::sort(dt.vecUnicode, std::greater{});
            {
                auto
                    itCur   = dt.vecUnicode.begin();
                while (itCur != dt.vecUnicode.end()) {
                    auto
                        itNext  = itCur + 1;
                    if (itNext != dt.vecUnicode.end() && (itNext->cEnd + 1) >= itCur->cBegin) {
                        itCur->cBegin   = itNext->cBegin;
                        itCur->cEnd     = std::max(itCur->cEnd, itNext->cEnd);
                        dt.vecUnicode.erase(itNext);
                    }
                    else
                        itCur   = itNext;
                }
            } {
                while (!dt.vecUnicode.empty()) {
                    auto&
                        r   = dt.vecUnicode.back();
                    if (r.cBegin < 128) {
                        for (char32_t c = r.cBegin; c <= std::min<char32_t>(127, r.cEnd); ++c) {
                            dt.arrAscii[(size_t)c >> 6uz] |=
                                ((uint64_t)1 << ((uint64_t)c & 63));
                        }

                        if (r.cEnd >= 128) {
                            r.cBegin    = 128;
                            break;
                        }
                        else {
                            dt.vecUnicode.pop_back();
                            continue;
                        }
                    } else
                        break;
                }
            }
        }

        template<CharRange... args>
        consteval SetData
        makeRanges() {
            SetData
                dt  = {.vecUnicode = {args...}};
            filterRanges(dt);
            return dt;
        }

        template<__impl::SortedU32FixedString str>
        consteval SetData
        makeRangesFromChars() {
            SetData
                dt  = {};
            StringView<char32_t>
                strvSet = (StringView<char32_t>)str;
            if (strvSet.ends_with(U'\0'))
                strvSet.remove_suffix(1);

            for (char32_t c : strvSet) {
                if (c < 128) {
                    dt.arrAscii[(size_t)c >> 6] |=
                        ((uint64_t)1 << ((uint64_t)c & 63));
                }
                else {
                    auto
                        it  = std::ranges::lower_bound(
                                dt.vecUnicode, CharRange{c, c}, std::greater{});
                    if (it != dt.vecUnicode.end() && c == it->cEnd + 1) {
                        it->cEnd++;
                    }
                    else {
                        dt.vecUnicode.insert(
                            it, CharRange{c, c});
                    }
                }
            }

            return dt;
        }

        template<size_t N>
        struct CharSet {
            std::array<CharRange, N>
                arrUnicode  = {};
            std::array<uint64_t, 2>
                arrAscii    = {0, 0};

            constexpr bool
            contains(char c) const noexcept {
                return (bool)(
                    this->arrAscii[(size_t)c >> 6] &
                        ((uint64_t)1 << ((uint64_t)c & 63))
                );
            }

            constexpr bool
            contains(char32_t c) const noexcept {
                if (c < 128)
                    return this->contains((char)c);
                else {
                    auto
                        it  = std::ranges::lower_bound(
                            this->arrUnicode, CharRange{c, c}, std::greater{});
                    return it != this->arrUnicode.end() && c <= it->cEnd;
                }
            }
        };

        template<CharSet lhs, CharSet rhs>
        consteval SetData
        concatSetData() noexcept {
            SetData
                dt;
            for (const CharRange& rng : lhs.arrUnicode)
                dt.vecUnicode.push_back(rng);
            for (const CharRange& rng : rhs.arrUnicode)
                dt.vecUnicode.push_back(rng);
            for (size_t i = 0; i != dt.arrAscii.size(); ++i)
                dt.arrAscii[i]  = lhs.arrAscii[i] | rhs.arrAscii[i];
            filterRanges(dt);
            return dt;
        }

        template<CharSet lhs, CharSet rhs>
        consteval auto
        Concat() noexcept {
            constexpr size_t
                uCount  = concatSetData<lhs, rhs>().vecUnicode.size();
            SetData
                dt      = concatSetData<lhs, rhs>();
            CharSet<uCount>
                set     = {};
            for (size_t i = 0; i != set.arrUnicode.size(); ++i)
                set.arrUnicode[i]   = dt.vecUnicode[i];
            for (size_t i = 0; i != set.arrAscii.size(); ++i)
                set.arrAscii[i]     = dt.arrAscii[i];
            return CharSet{set};
        }
    }

    template<__impl::CharSet lhs, __impl::CharSet rhs, __impl::CharSet... args>
    consteval auto Concat() {
        constexpr auto
            temp    = __impl::Concat<lhs, rhs>();
        if constexpr (sizeof...(args) > 0)
            return Concat<temp, args...>();
        else
            return __impl::CharSet{temp};
    }

    template<__impl::CharRange... args>
        requires((args.cBegin <= args.cEnd) && ...)
    constexpr auto
    CharRanges() {
        constexpr size_t
            uCount  = __impl::makeRanges<args...>().vecUnicode.size();
        __impl::SetData
            dt      = __impl::makeRanges<args...>();
        __impl::CharSet<uCount>
            set     = { .arrAscii = dt.arrAscii };

        for (size_t i = 0; i != set.arrUnicode.size(); ++i) {
            set.arrUnicode[i]   = dt.vecUnicode[i];
        }

        return __impl::CharSet<uCount>{set};
    }

    template<__impl::SortedU32FixedString str>
        requires (str.size() > 0)
    constexpr auto
    CharSet() {
        constexpr size_t
            uCount  = __impl::makeRangesFromChars<str>().vecUnicode.size();
        __impl::SetData
            dt      = __impl::makeRangesFromChars<str>();
        __impl::CharSet<uCount>
            set     = { .arrAscii = dt.arrAscii };

        for (size_t i = 0; i != set.arrUnicode.size(); ++i) {
            set.arrUnicode[i]   = dt.vecUnicode[i];
        }

        return __impl::CharSet<uCount>{set};
    }

    inline constexpr __impl::CharSet
    Digit       = CharRanges<{'0', '9'}>();

    inline constexpr __impl::CharSet
    HexDigit    = Concat<Digit, CharRanges<{'a', 'f'}, {'A', 'F'}>()>();

    inline constexpr __impl::CharSet
    OctDigit    = CharRanges<{'0', '7'}>();

    inline constexpr __impl::CharSet
    BinDigit    = CharRanges<{'0', '1'}>();

    inline constexpr __impl::CharSet
    Uppercase   = CharRanges<{'A', 'Z'}>();

    inline constexpr __impl::CharSet
    Lowercase   = CharRanges<{'a', 'z'}>();

    inline constexpr __impl::CharSet
    Alpha       = Concat<Uppercase, Lowercase>();

    inline constexpr __impl::CharSet
    Alnum       = Concat<Alpha, Digit>();

    inline constexpr __impl::CharSet
    Space       = CharSet<U" \t\v\r\f">();

    inline constexpr __impl::CharSet
    LineBreak   = CharSet<U"\n">();
}