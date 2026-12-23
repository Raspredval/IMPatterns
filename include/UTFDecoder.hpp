#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <bit>
#include <cstdint>
#include <concepts>
#include <optional>

namespace imp {
    namespace __impl {
        template<typename T, typename... Args>
        concept any_of =
            (std::same_as<T, Args> || ...);

        template<typename T, typename... Args>
        concept not_any_of =
            !any_of<T, Args...>;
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
            using char_type = char;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;
                if (itCur != itEnd)
                    optc    = *itCur++;

                return optc;
            }
        };

        template<>
        struct decoder<char8_t> {
            using data_type = char8_t;
            using char_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;

                if (itCur == itEnd)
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
                    if (itCur == itEnd)
                        return optc;
                    c8      = *itCur++;
                    if (!isTrail(c8))
                        return optc;
                    c32     = (c32 << 6) | (c8 & 0b0011'1111);
                    [[fallthrough]];

                case 3:
                    if (itCur == itEnd)
                        return optc;
                    c8      = *itCur++;
                    if (!isTrail(c8))
                        return optc;
                    c32     = (c32 << 6) | (c8 & 0b0011'1111);
                    [[fallthrough]];

                case 2:
                    if (itCur == itEnd)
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
            using data_type = char16le_t;
            using char_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;

                if (itCur == itEnd)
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

                if (itCur == itEnd)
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
            using data_type = char16be_t;
            using char_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;

                if (itCur == itEnd)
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

                if (itCur == itEnd)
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
            using data_type = char16bom_t;
            using char_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd, std::endian endianness) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;

                if (itCur == itEnd)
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

                if (itCur == itEnd)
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
        struct decoder<char16_t> {
            using data_type = char16_t;
            using char_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                using decoder_impl  =
                    std::conditional_t<std::endian::native == std::endian::little,
                        decoder<char16le_t>, decoder<char16be_t>>;
                static_assert(std::same_as<
                    std::underlying_type_t<decoder_impl::data_type>, char16_t>);
                return decoder_impl::decode(
                    (decoder_impl::iter_type&)itCur,
                    (decoder_impl::iter_type)itEnd);
            }
        };

        template<>
        struct decoder<char32le_t> {
            using data_type = char32le_t;
            using char_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;
                if (itCur != itEnd) {
                    uint32_t
                        c   = (uint32_t)*itCur++;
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
            using data_type = char32be_t;
            using char_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;
                if (itCur != itEnd) {
                    uint32_t
                        c   = (uint32_t)*itCur++;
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
            using data_type = char32bom_t;
            using char_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd, std::endian endianness) noexcept {
                std::optional<char_type>
                    optc    = std::nullopt;
                if (itCur != itEnd) {
                    uint32_t
                        c   = (uint32_t)*itCur++;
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
        struct decoder<char32_t> {
            using data_type = char32_t;
            using char_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<char_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                using decoder_impl  =
                    std::conditional_t<std::endian::native == std::endian::little,
                        decoder<char32le_t>, decoder<char32be_t>>;
                static_assert(std::same_as<
                    std::underlying_type_t<decoder_impl::data_type>, char32_t>);
                return decoder_impl::decode(
                    (decoder_impl::iter_type&)itCur,
                    (decoder_impl::iter_type)itEnd);
            }
        };
    }
}