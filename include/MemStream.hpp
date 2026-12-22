#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <bit>
#include <span>
#include <cstdint>
#include <optional>
#include <algorithm>

#include "StringView.hpp"

namespace imp {
    namespace __impl {
        template<typename T, typename... Args>
        concept any_of =
            (std::same_as<T, Args> || ...);
    }

    enum class char16le_t : char16_t;
    enum class char16be_t : char16_t;
    enum class char16bom_t: char16_t;
    enum class char32le_t : char32_t;
    enum class char32be_t : char32_t;
    enum class char32bom_t: char32_t;

    template<typename T>
    concept CharType =
        __impl::any_of<T,
            char, char8_t,
            char16_t, char16le_t, char16be_t, char16bom_t,
            char32_t, char32le_t, char32be_t, char32bom_t>;

    namespace __impl {
        inline constexpr bool
        isValidCodepoint(char32_t c) noexcept {
            return (c <= 0x10FFFF) && (c < 0xD800 || c > 0xDFFF);
        }

        inline constexpr bool
        isHighSurrogate(char16_t c) noexcept {
            return c >= 0xD800 && c <= 0xDBFF;
        }

        inline constexpr bool
        isLowSurrogate(char16_t c) noexcept {
            return c >= 0xDC00 && c <= 0xDFFF;
        }

        inline constexpr int
        bytesPerCodepoint(char16_t c) noexcept {
            return (1 + (c >= 0xD800 && c <= 0xDFFF)) << 1;
        }

        static constexpr int
        bytesPerCodepoint(char8_t c) noexcept {
            if (c < 128)
                return 1;
            int
                iLeadOnes   = std::countl_one<uint8_t>(c);
            switch (iLeadOnes) {
            case 2:
            case 3:
            case 4:
                return iLeadOnes;

            default:
                return -1;
            }
        }

        static constexpr bool
        isTrail(char8_t c8) noexcept {
            uint8_t
                c   = c8;
            return (c & 0b1100'0000) == 0b1000'0000;
        }

        inline constexpr int
        widthUTF8(char32_t c) noexcept {
            if (c < 128)
                return 1;
            if (c < 2048)
                return 2;
            if (c < 65'536)
                return 3;
            else
                return 4;
        }

        inline constexpr int
        widthUTF16(char32_t c) noexcept {
            return (1 + (c > 0xFFFF)) << 1;
        }

        template<CharType T>
        struct decoder;

        template<>
        struct decoder<char> {
            using data_type = char;
            using span_type = std::span<const data_type>;
            using span_iter = span_type::const_iterator;
            using char_type = char;

            static constexpr std::optional<char_type>
            decode(span_type spnData, span_iter& itCur) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;
                if (itCur != spnData.end())
                    optc    = *itCur++;

                return optc;
            }
        };

        template<>
        struct decoder<char8_t> {
            using data_type = char8_t;
            using span_type = std::span<const data_type>;
            using span_iter = span_type::const_iterator;
            using char_type = char32_t;

            static constexpr std::optional<char_type>
            decode(span_type spnData, span_iter& itCur) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;

                if (itCur == spnData.end())
                    return optc;

                uint8_t
                    c8      = *itCur++;

                int
                    iBytes  = bytesPerCodepoint((char8_t)c8);
                if (iBytes < 0)
                    return optc;

                if (iBytes == 1) {
                    optc    = (char32_t)c8;
                    return optc;
                }

                uint32_t
                    c32     = c8 & ((1 << (7 - iBytes)) - 1);
                switch (iBytes) {
                case 4:
                    if (itCur == spnData.end())
                        return optc;
                    c8      = *itCur++;
                    if (!isTrail(c8))
                        return optc;
                    c32     = (c32 << 6) | (c8 & 0b0011'1111);
                    [[fallthrough]];

                case 3:
                    if (itCur == spnData.end())
                        return optc;
                    c8      = *itCur++;
                    if (!isTrail(c8))
                        return optc;
                    c32     = (c32 << 6) | (c8 & 0b0011'1111);
                    [[fallthrough]];

                case 2:
                    if (itCur == spnData.end())
                        return optc;
                    c8      = *itCur++;
                    if (!isTrail(c8))
                        return optc;
                    c32     = (c32 << 6) | (c8 & 0b0011'1111);
                }

                if (!isValidCodepoint(c32) || widthUTF8(c32) != iBytes)
                    return optc;

                optc        = (char32_t)c32;
                return optc;
            }
        };

        template<>
        struct decoder<char16le_t> {
            using data_type = char16_t;
            using span_type = std::span<const data_type>;
            using span_iter = span_type::const_iterator;
            using char_type = char32_t;

            static constexpr std::optional<char_type>
            decode(span_type spnData, span_iter& itCur) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;

                if (itCur == spnData.end())
                    return optc;

                uint16_t
                    c16     = (uint16_t)*itCur++;
                if constexpr (std::endian::native != std::endian::little) {
                    c16     = std::byteswap(c16);
                }

                int
                    iBytes  = bytesPerCodepoint((char16_t)c16);

                if (iBytes == 2) {
                    optc    = (char16_t)c16;
                    return optc;
                }

                if (itCur == spnData.end())
                    return optc;

                if (!isHighSurrogate(c16))
                    return optc;
                uint32_t
                    uHigh   = (uint32_t)c16 - 0xD800;

                c16         = (uint16_t)*itCur++;
                if constexpr (std::endian::native != std::endian::little) {
                    c16     = std::byteswap(c16);
                }

                if (!isLowSurrogate(c16))
                    return optc;
                uint32_t
                    uLow    = (uint32_t)c16 - 0xDC00;

                uint32_t
                    c32     = 0x10000 + uHigh * 0x400 + uLow;


                if (!isValidCodepoint(c32) || widthUTF16((char32_t)c32) != iBytes)
                    return optc;

                optc        = (char32_t)c32;
                return optc;
            }
        };

        template<>
        struct decoder<char16be_t> {
            using data_type = char16_t;
            using span_type = std::span<const data_type>;
            using span_iter = span_type::const_iterator;
            using char_type = char32_t;

            static constexpr std::optional<char_type>
            decode(span_type spnData, span_iter& itCur) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;

                if (itCur == spnData.end())
                    return optc;

                uint16_t
                    c16     = (uint16_t)*itCur++;
                if constexpr (std::endian::native != std::endian::big) {
                    c16     = (uint16_t)((c16 >> 8) | (c16 << 8));
                }

                int
                    iBytes  = bytesPerCodepoint((char16_t)c16);

                if (iBytes == 2) {
                    optc    = (char16_t)c16;
                    return optc;
                }

                if (itCur == spnData.end())
                    return optc;

                if (!isHighSurrogate(c16))
                    return optc;
                uint32_t
                    uHigh   = (uint32_t)c16 - 0xD800;

                c16         = (uint16_t)*itCur++;
                if constexpr (std::endian::native != std::endian::big) {
                    c16     = (uint16_t)((c16 >> 8) | (c16 << 8));
                }

                if (!isLowSurrogate(c16))
                    return optc;
                uint32_t
                    uLow    = (uint32_t)c16 - 0xDC00;

                uint32_t
                    c32     = 0x10000 + uHigh * 0x400 + uLow;


                if (!isValidCodepoint(c32) || widthUTF16(c32) != iBytes)
                    return optc;

                optc        = (char32_t)c32;
                return optc;
            }
        };

        template<>
        struct decoder<char16bom_t> {
            using data_type = char16_t;
            using span_type = std::span<const data_type>;
            using span_iter = span_type::const_iterator;
            using char_type = char32_t;

            static constexpr std::optional<char_type>
            decode(span_type spnData, span_iter& itCur, std::endian endianness) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;

                if (itCur == spnData.end())
                    return optc;

                uint16_t
                    c16     = (uint16_t)*itCur++;
                if (std::endian::native != endianness) {
                    c16     = (uint16_t)((c16 >> 8) | (c16 << 8));
                }

                int
                    iBytes  = bytesPerCodepoint((char16_t)c16);

                if (iBytes == 2) {
                    optc    = (char16_t)c16;
                    return optc;
                }

                if (itCur == spnData.end())
                    return optc;

                if (!isHighSurrogate(c16))
                    return optc;
                uint32_t
                    uHigh   = (uint32_t)c16 - 0xD800;

                c16         = (uint16_t)*itCur++;
                if (std::endian::native != endianness) {
                    c16     = (uint16_t)((c16 >> 8) | (c16 << 8));
                }

                if (!isLowSurrogate(c16))
                    return optc;
                uint32_t
                    uLow    = (uint32_t)c16 - 0xDC00;

                uint32_t
                    c32     = 0x10000 + uHigh * 0x400 + uLow;


                if (!isValidCodepoint(c32) || widthUTF16(c32) != iBytes)
                    return optc;

                optc        = (char32_t)c32;
                return optc;
            }
        };

        template<>
        struct decoder<char16_t> : public
            std::conditional_t<
                std::endian::native == std::endian::little,
                decoder<char16le_t>,
                decoder<char16be_t>
            >{};

        template<>
        struct decoder<char32le_t> {
            using data_type = char32_t;
            using span_type = std::span<const data_type>;
            using span_iter = span_type::const_iterator;
            using char_type = char32_t;

            static constexpr std::optional<char_type>
            decode(span_type spnData, span_iter& itCur) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;
                if (itCur != spnData.end()) {
                    char32_t
                        c   = *itCur++;
                    if constexpr (std::endian::native != std::endian::little) {
                        c   = std::byteswap(c);
                    }

                    if (isValidCodepoint(c))
                        optc    = c;
                }

                return optc;
            }
        };

        template<>
        struct decoder<char32be_t> {
            using data_type = char32_t;
            using span_type = std::span<const data_type>;
            using span_iter = span_type::const_iterator;
            using char_type = char32_t;

            static constexpr std::optional<char_type>
            decode(span_type spnData, span_iter& itCur) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;
                if (itCur != spnData.end()) {
                    char32_t
                        c   = *itCur++;
                    if constexpr (std::endian::native != std::endian::big) {
                        c   = std::byteswap(c);
                    }

                    if (isValidCodepoint(c))
                        optc    = c;
                }

                return optc;
            }
        };

        template<>
        struct decoder<char32bom_t> {
            using data_type = char32_t;
            using span_type = std::span<const data_type>;
            using span_iter = span_type::const_iterator;
            using char_type = char32_t;

            static constexpr std::optional<char_type>
            decode(span_type spnData, span_iter& itCur, std::endian endianness) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;
                if (itCur != spnData.end()) {
                    char32_t
                        c   = *itCur++;
                    if (std::endian::native != endianness) {
                        c   = std::byteswap(c);
                    }

                    if (isValidCodepoint(c))
                        optc    = c;
                }

                return optc;
            }
        };

        template<>
        struct decoder<char32_t> : public
            std::conditional_t<
                std::endian::native == std::endian::little,
                decoder<char32le_t>,
                decoder<char32be_t>
            >{};
    }

    namespace __impl {
        template<CharType T>
        class MemStream {
        public:
            using data_type = __impl::decoder<T>::data_type;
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

        protected:
            MemStream() = default;

            span_type
                spnData;
            span_iter
                itPos;
        };
    }

    template<CharType T>
    class MemStream : public __impl::MemStream<T> {
    public:
        using __impl::MemStream<T>::MemStream;
    };

    template<>
    class MemStream<char16le_t> : public __impl::MemStream<char16le_t> {
    public:
        MemStream(span_type spnData, bool bCheckBOM = false) {
            static constexpr char16_t
                LE_BOM  = (std::endian::native == std::endian::little)
                    ? u'\uFEFF' : std::byteswap(u'\uFEFF');

            imp::StringView<char16_t>
                strvData    = { spnData.data(), spnData.size() };
            if (bCheckBOM) {
                if (strvData.starts_with(LE_BOM))
                    strvData.remove_prefix(1);
                else
                    strvData    = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.begin();
        }
    };

    template<>
    class MemStream<char16be_t> : public __impl::MemStream<char16be_t> {
    public:
        MemStream(span_type spnData, bool bCheckBOM = false) {
            static constexpr char16_t
                BE_BOM  = (std::endian::native == std::endian::big)
                    ? u'\uFEFF' : std::byteswap(u'\uFEFF');

            imp::StringView<char16_t>
                strvData    = { spnData.data(), spnData.size() };
            if (bCheckBOM) {
                if (strvData.starts_with(BE_BOM))
                    strvData.remove_prefix(1);
                else
                    strvData    = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.begin();
        }
    };

    template<>
    class MemStream<char16bom_t> : public __impl::MemStream<char16bom_t> {
    public:
        MemStream(span_type spnData) {
            static constexpr char16_t
                LE_BOM  = (std::endian::native == std::endian::little)
                    ? u'\uFEFF' : std::byteswap(u'\uFEFF'),
                BE_BOM  = (std::endian::native == std::endian::big)
                    ? u'\uFEFF' : std::byteswap(u'\uFEFF');

            imp::StringView<char16_t>
                strvData    = { spnData.data(), spnData.size() };
            if (strvData.starts_with(LE_BOM)) {
                this->endianness    = std::endian::little;
                strvData.remove_prefix(1);
            }
            else if (strvData.starts_with(BE_BOM)) {
                this->endianness    = std::endian::big;
                strvData.remove_prefix(1);
            }
            else {
                this->endianness    = {};
                strvData            = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.begin();
        }

        std::optional<char_type>
        Read() noexcept {
            return __impl::decoder<char16bom_t>::decode(
                this->spnData, this->itPos, this->endianness);
        }

        std::endian
        Endianness() const noexcept {
            return this->endianness;
        }

    private:
        std::endian
            endianness;
    };

    template<>
    class MemStream<char32le_t> : public __impl::MemStream<char32le_t> {
    public:
        MemStream(span_type spnData, bool bCheckBOM = false) {
            static constexpr char32_t
                LE_BOM  = (std::endian::native == std::endian::little)
                    ? U'\uFEFF' : std::byteswap(U'\uFEFF');

            imp::StringView<char32_t>
                strvData    = { spnData.data(), spnData.size() };
            if (bCheckBOM) {
                if (strvData.starts_with(LE_BOM))
                    strvData.remove_prefix(1);
                else
                    strvData    = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.begin();
        }
    };

    template<>
    class MemStream<char32be_t> : public __impl::MemStream<char32be_t> {
    public:
        MemStream(span_type spnData, bool bCheckBOM = false) {
            static constexpr char32_t
                BE_BOM  = (std::endian::native == std::endian::big)
                    ? U'\uFEFF' : std::byteswap(U'\uFEFF');

            imp::StringView<char32_t>
                strvData    = { spnData.data(), spnData.size() };
            if (bCheckBOM) {
                if (strvData.starts_with(BE_BOM))
                    strvData.remove_prefix(1);
                else
                    strvData    = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.begin();
        }
    };

    template<>
    class MemStream<char32bom_t> : public __impl::MemStream<char32bom_t> {
    public:
        MemStream(span_type spnData) {
            static constexpr char32_t
                LE_BOM  = (std::endian::native == std::endian::little)
                    ? U'\uFEFF' : std::byteswap(U'\uFEFF'),
                BE_BOM  = (std::endian::native == std::endian::big)
                    ? U'\uFEFF' : std::byteswap(U'\uFEFF');

            imp::StringView<char32_t>
                strvData    = { spnData.data(), spnData.size() };
            if (strvData.starts_with(LE_BOM)) {
                this->endianness    = std::endian::little;
                strvData.remove_prefix(1);
            }
            else if (strvData.starts_with(BE_BOM)) {
                this->endianness    = std::endian::big;
                strvData.remove_prefix(1);
            }
            else {
                this->endianness    = {};
                strvData            = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.begin();
        }

        std::optional<char_type>
        Read() noexcept {
            return __impl::decoder<char32bom_t>::decode(
                this->spnData, this->itPos, this->endianness);
        }

        std::endian
        Endianness() const noexcept {
            return this->endianness;
        }

    private:
        std::endian
            endianness;
    };
}