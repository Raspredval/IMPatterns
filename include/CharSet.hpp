#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <cstddef>
#include <cstdint>

namespace imp {
    struct AsciiCharSet {
        template<size_t n>
            requires (n > 1)
        constexpr AsciiCharSet(const char (&lpcSet)[n]) noexcept {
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

        friend constexpr AsciiCharSet&
        operator+=(AsciiCharSet& lhs, const AsciiCharSet& rhs) noexcept {
            for (size_t i = 0; i != 2; ++i) {
                lhs.lpMap[i] |= rhs.lpMap[i];
            }

            return lhs;
        }

        friend constexpr AsciiCharSet&
        operator-=(AsciiCharSet& lhs, const AsciiCharSet& rhs) noexcept {
            for (size_t i = 0; i != 2; ++i) {
                lhs.lpMap[i] &= ~rhs.lpMap[i];
            }

            return lhs;
        }

        friend constexpr AsciiCharSet
        operator+(const AsciiCharSet& lhs, const AsciiCharSet& rhs) noexcept {
            AsciiCharSet
                result  = lhs;
            return result += rhs;
        }

        friend constexpr AsciiCharSet
        operator-(const AsciiCharSet& lhs, const AsciiCharSet& rhs) noexcept {
            AsciiCharSet
                result  = lhs;
            return result -= rhs;
        }

        uint64_t
            lpMap[2] = {0,0};
    };

    namespace ascii {
        inline constexpr AsciiCharSet
        Digit       = {"0123456789"};

        inline constexpr AsciiCharSet
        HexDigit    = Digit + "abcdefABCDEF";

        inline constexpr AsciiCharSet
        OctDigit    = {"01234567"};

        inline constexpr AsciiCharSet
        BinDigit    = {"01"};

        inline constexpr AsciiCharSet
        Uppercase   = {"ABCDEFGHIJKLMNOPQRSTUVWXYZ"};

        inline constexpr AsciiCharSet
        Lowercase   = {"abcdefghijklmnopqrstuvwxyz"};

        inline constexpr AsciiCharSet
        Alpha       = Uppercase + Lowercase;

        inline constexpr AsciiCharSet
        Alnum       = Alpha + Digit;

        inline constexpr AsciiCharSet
        Space       = {" \t\v\r\f"};

        inline constexpr AsciiCharSet
        LineBreak   = {"\n"};
    }
}