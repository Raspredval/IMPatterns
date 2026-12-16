#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <array>
#include <string_view>

namespace imp {
    template<typename CharT, size_t N>
        requires (N > 1)
    struct FixedString {
        consteval FixedString(const CharT (&szData)[N]) {
            for (size_t i = 0; i != N; ++i) {
                this->arrData[i] = szData[i];
            }
        }

        static constexpr size_t
        size() noexcept {
            return N - 1;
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

        std::array<CharT, N>
            arrData;
    };
}