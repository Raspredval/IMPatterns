#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <span>
#include <cstdint>
#include <optional>
#include <algorithm>

#include <boost/locale/utf.hpp>

namespace imp {
    namespace __impl {
        template<typename T, typename... Args>
        concept any_of =
            (std::same_as<T, Args> || ...);

        template<typename T>
        concept CharType =
            __impl::any_of<T, char, char8_t, char16_t, char32_t>;

        template<CharType T>
        struct decoder {
            using span_type = std::span<const T>;
            using span_iter = span_type::const_iterator;
            using char_type = char32_t;

            static std::optional<char_type>
            decode(span_type spnData, span_iter& itCur) noexcept {
                namespace utf = boost::locale::utf;

                std::optional<char_type>
                    optc    = std::nullopt;
                char_type
                    c       = utf::utf_traits<T>::decode(itCur, spnData.end());
                if (utf::is_valid_codepoint(c))
                    optc    = c;

                return optc;
            }
        };

        template<>
        struct decoder<char> {
            using span_type = std::span<const char>;
            using span_iter = span_type::const_iterator;
            using char_type = char;

            static std::optional<char_type>
            decode(span_type spnData, span_iter& itCur) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;
                if (itCur != spnData.end())
                    optc    = *itCur++;

                return optc;
            }
        };
    }

    template<__impl::CharType T>
    class MemStream {
    public:
        using span_type = __impl::decoder<T>::span_type;
        using span_iter = __impl::decoder<T>::span_iter;
        using char_type = __impl::decoder<T>::char_type;

        MemStream(span_type spnData) :
            spnData(spnData), itPos(spnData.begin())
        {}

        bool
        Bad() const noexcept {
            return this->spnData.data() == nullptr;
        }

        operator bool() const noexcept {
            return !this->Bad();
        }

        std::optional<char_type>
        Read() noexcept {
            return __impl::decoder<T>::decode(
                this->spnData, this->itPos);
        }

        void
        SetPos(intptr_t iNewPos) noexcept {
            this->itPos = std::clamp<span_iter>(
                            this->spnData.begin() + iNewPos,
                            this->spnData.begin(), this->spnData.end());
        }

        intptr_t
        GetPos() const noexcept {
            return this->itPos - this->spnData.begin();
        }

        intptr_t
        Begin() const noexcept {
            return 0;
        }

        intptr_t
        End() const noexcept {
            return (intptr_t)this->spnData.size();
        }

        span_type
        StreamData() const noexcept {
            return this->spnData;
        }

    private:
        span_type
            spnData;
        span_iter
            itPos;
    };
}