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

    template<std::endian endianness>
    struct implEndian :
        public std::integral_constant<int, 0>{};

    template<>
    struct implEndian<std::endian::little> :
        public std::integral_constant<int, 67>{};

    template<>
    struct implEndian<std::endian::big> :
        public std::integral_constant<int, 69>{};

    template<std::endian endianness>
    constexpr int
        implEndian_v = implEndian<endianness>::value;

    enum class Endian : int {
        Other   = 0,
        Little  = implEndian_v<std::endian::little>,
        Big     = implEndian_v<std::endian::big>,
        Native  = implEndian_v<std::endian::native>
    };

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
            using cdpt_type = char;
            using iter_type = const data_type*;

            static constexpr std::optional<cdpt_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<cdpt_type>
                    optc    = std::nullopt;
                if (itCur != itEnd)
                    optc    = *itCur++;

                return optc;
            }
        };

        template<>
        struct decoder<char8_t> {
            using data_type = char8_t;
            using cdpt_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<cdpt_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<cdpt_type>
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

        template<typename DataT, Endian endianness>
            requires (sizeof(DataT) == sizeof(char16_t))
        struct utf16_decoder_impl {
            using data_type = DataT;
            using cdpt_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<cdpt_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<cdpt_type>
                    optc    = std::nullopt;

                if (itCur == itEnd)
                    return optc;

                uint16_t
                    c16     = (uint16_t)*itCur++;
                if constexpr (Endian::Native != endianness) {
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
                if constexpr (Endian::Native != endianness) {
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

        template<typename CharT>
        struct utf16_decoder_impl<CharT, Endian::Other> {
            using data_type = CharT;
            using cdpt_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<cdpt_type>
            decode(iter_type& itCur, iter_type itEnd, Endian endianness) noexcept {
                std::optional<cdpt_type>
                    optc    = std::nullopt;

                if (itCur == itEnd)
                    return optc;

                uint16_t
                    c16     = (uint16_t)*itCur++;
                if (Endian::Native != endianness) {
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
                if (Endian::Native != endianness) {
                    c16     = std::byteswap(c16);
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
        struct decoder<char16le_t> :
            public utf16_decoder_impl<char16le_t, Endian::Little>{};

        template<>
        struct decoder<char16be_t> :
            public utf16_decoder_impl<char16be_t, Endian::Big>{};

        template<>
        struct decoder<char16bom_t> :
            public utf16_decoder_impl<char16bom_t, Endian::Other>{};

        template<>
        struct decoder<char16_t> :
            public utf16_decoder_impl<char16_t, Endian::Native>{};

        template<typename DataT, Endian endianness>
            requires (sizeof(DataT) == sizeof(char32_t))
        struct utf32_decoder_impl {
            using data_type = DataT;
            using cdpt_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<cdpt_type>
            decode(iter_type& itCur, iter_type itEnd) noexcept {
                std::optional<cdpt_type>
                    optc    = std::nullopt;
                if (itCur != itEnd) {
                    uint32_t
                        c   = (uint32_t)*itCur++;
                    if constexpr (Endian::Native != endianness) {
                        c   = std::byteswap(c);
                    }

                    if (isValidCodepoint(c))
                        optc    = c;
                }

                return optc;
            }
        };

        template<typename DataT>
        struct utf32_decoder_impl<DataT, Endian::Other> {
            using data_type = DataT;
            using cdpt_type = char32_t;
            using iter_type = const data_type*;

            static constexpr std::optional<cdpt_type>
            decode(iter_type& itCur, iter_type itEnd, Endian endianness) noexcept {
                std::optional<cdpt_type>
                    optc    = std::nullopt;
                if (itCur != itEnd) {
                    uint32_t
                        c   = (uint32_t)*itCur++;
                    if (Endian::Native != endianness) {
                        c   = std::byteswap(c);
                    }

                    if (isValidCodepoint(c))
                        optc    = c;
                }

                return optc;
            }
        };

        template<>
        struct decoder<char32le_t> :
            public utf32_decoder_impl<char32le_t, Endian::Little>{};

        template<>
        struct decoder<char32be_t> :
            public utf32_decoder_impl<char32be_t, Endian::Big>{};

        template<>
        struct decoder<char32bom_t> :
            public utf32_decoder_impl<char32bom_t, Endian::Other>{};

        template<>
        struct decoder<char32_t> :
            public utf32_decoder_impl<char32_t, Endian::Native>{};
    }
}