#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <array>
#include <string_view>

namespace imp {
    namespace __impl {
        template<typename CharT, size_t n>
        inline std::array<CharT, n>
        constexpr makeArray(const CharT (&szData)[n]) noexcept {
            std::array<CharT, n>
                arrResult;
            for (size_t i = 0; i != n; ++i)
                arrResult[i] = szData[i];

            return arrResult;
        }
    }

    template<typename CharT, size_t n>
        requires (n > 1)
    struct FixedString {
        consteval FixedString(const CharT (&szData)[n]) :
            arrData{__impl::makeArray(szData)} {}

        static constexpr size_t
        size() noexcept {
            return n - 1;
        }

        constexpr const CharT*
        c_str() const noexcept {
            return this->arrData.data();
        }

        constexpr const CharT*
        begin() const noexcept {
            return this->c_str();
        }

        constexpr const CharT*
        end() const noexcept {
            return this->c_str() + FixedString::size();
        }

        constexpr bool
        contains(CharT c) const noexcept {
            for (size_t i = 0; i != FixedString::size(); ++i) {
                if (this->arrData[i] == c)
                    return true;
            }

            return false;
        }

        explicit constexpr
        operator std::basic_string_view<CharT>() const noexcept {
            return { this->c_str(), this->size() };
        }

        constexpr CharT
        operator[](size_t uIndex) const noexcept {
            return this->arrData[uIndex];
        }

        const std::array<CharT, n>
            arrData;
    };

    template<size_t n>
    using FixedAsciiString =
        FixedString<char, n>;

    template<size_t n>
    using UTF8AsciiString =
        FixedString<char8_t, n>;

    template<size_t n>
    using UTF16AsciiString =
        FixedString<char16_t, n>;

    template<size_t n>
    using UTF32AsciiString =
        FixedString<char32_t, n>;
}