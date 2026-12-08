#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <cstddef>
#include <cstdint>

namespace imp {
    struct CharSet {
        template<size_t n>
            requires (n > 1)
        constexpr CharSet(const char (&lpcSet)[n]) noexcept {
            for (size_t i = 0; i != (n - 1); ++i) {
                this->insert(lpcSet[i]);
            }
        }

        constexpr void
        insert(char c) {
            uint64_t
                uc  = (uint64_t)(c & 0x7f);
            this->lpMap[uc >> 6] |= (uint64_t)1 << (uc & 63);
        }

        constexpr void
        remove(char c) noexcept {
            uint64_t
                uc  = (uint64_t)(c & 0x7f);
            this->lpMap[uc >> 6] &= ~((uint64_t)1 << (uc & 63));
        }

        constexpr bool
        contains(char c) const noexcept {
            uint64_t
                uc  = (uint64_t)(c & 0x7f);
            return (this->lpMap[uc >> 6] & ((uint64_t)1 << (uc & 63))) != 0;
        }

        friend constexpr CharSet&
        operator+=(CharSet& lhs, const CharSet& rhs) noexcept {
            for (size_t i = 0; i != 2; ++i) {
                lhs.lpMap[i] |= rhs.lpMap[i];
            }

            return lhs;
        }

        friend constexpr CharSet&
        operator-=(CharSet& lhs, const CharSet& rhs) noexcept {
            for (size_t i = 0; i != 2; ++i) {
                lhs.lpMap[i] &= ~rhs.lpMap[i];
            }

            return lhs;
        }

        friend constexpr CharSet
        operator+(const CharSet& lhs, const CharSet& rhs) noexcept {
            CharSet
                result  = lhs;
            return result += rhs;
        }

        friend constexpr CharSet
        operator-(const CharSet& lhs, const CharSet& rhs) noexcept {
            CharSet
                result  = lhs;
            return result -= rhs;
        }

        uint64_t
            lpMap[2] = {0,0};
    };

    inline constexpr CharSet
    Digit       = {"0123456789"};

    inline constexpr CharSet
    HexDigit    = Digit + "abcdefABCDEF";

    inline constexpr CharSet
    OctDigit    = {"01234567"};

    inline constexpr CharSet
    BinDigit    = {"01"};

    inline constexpr CharSet
    Uppercase   = {"ABCDEFGHIJKLMNOPQRSTUVWXYZ"};

    inline constexpr CharSet
    Lowercase   = {"abcdefghijklmnopqrstuvwxyz"};

    inline constexpr CharSet
    Alpha       = Uppercase + Lowercase;

    inline constexpr CharSet
    Alnum       = Alpha + Digit;

    inline constexpr CharSet
    Space       = {" \t\v\r\f"};

    inline constexpr CharSet
    LineBreak   = {"\n"};
}