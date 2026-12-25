#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <span>
#include <cstdint>
#include <algorithm>
#include <string_view>

#include "UTFDecoder.hpp"

namespace imp {
    namespace __impl {
        template<CharType T>
        class MemStream {
        public:
            using data_type = typename __impl::decoder<T>::data_type;
            using cdpt_type = typename __impl::decoder<T>::cdpt_type;
            using iter_type = typename __impl::decoder<T>::iter_type;

            MemStream(std::span<const data_type> spnData) :
                spnData(spnData), itPos(spnData.data())
            {}

            bool
            Bad() const noexcept {
                return this->spnData.data() == nullptr;
            }

            operator bool() const noexcept {
                return !this->Bad();
            }

            std::optional<cdpt_type>
            Read() noexcept {
                return __impl::decoder<T>::decode(
                    this->itPos, this->spnData.data() + this->spnData.size());
            }

            void
            SetPos(intptr_t iNewPos) noexcept {
                this->itPos = std::clamp<iter_type>(
                                this->spnData.data() + iNewPos,
                                this->spnData.data(), this->spnData.data() + this->spnData.size());
            }

            intptr_t
            GetPos() const noexcept {
                return this->itPos - this->spnData.data();
            }

            intptr_t
            Begin() const noexcept {
                return 0;
            }

            intptr_t
            End() const noexcept {
                return (intptr_t)this->spnData.size();
            }

            std::span<const data_type>
            StreamData() const noexcept {
                return this->spnData;
            }

        protected:
            MemStream() = default;

            std::span<const data_type>
                spnData;
            iter_type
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
        MemStream(std::span<const char16le_t> spnData, bool bCheckBOM = false) {
            static constexpr char16le_t
                LE_BOM  = (char16le_t)(
                    (std::endian::native == std::endian::little)
                        ? u'\uFEFF' : std::byteswap(u'\uFEFF'));

            std::basic_string_view<char16le_t>
                strvData    = { spnData.data(), spnData.size() };
            if (bCheckBOM) {
                if (strvData.starts_with(LE_BOM))
                    strvData.remove_prefix(1);
                else
                    strvData    = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.data();
        }
    };

    template<>
    class MemStream<char16be_t> : public __impl::MemStream<char16be_t> {
    public:
        MemStream(std::span<const char16be_t> spnData, bool bCheckBOM = false) {
            static constexpr char16be_t
                BE_BOM  = (char16be_t)(
                    (std::endian::native == std::endian::big)
                        ? u'\uFEFF' : std::byteswap(u'\uFEFF'));

            std::basic_string_view<char16be_t>
                strvData    = { spnData.data(), spnData.size() };
            if (bCheckBOM) {
                if (strvData.starts_with(BE_BOM))
                    strvData.remove_prefix(1);
                else
                    strvData    = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.data();
        }
    };

    template<>
    class MemStream<char16bom_t> : public __impl::MemStream<char16bom_t> {
    public:
        MemStream(std::span<const char16bom_t> spnData) {
            static constexpr char16bom_t
                LE_BOM  = (char16bom_t)(
                    (std::endian::native == std::endian::little)
                        ? u'\uFEFF' : std::byteswap(u'\uFEFF')),
                BE_BOM  = (char16bom_t)(
                    (std::endian::native == std::endian::big)
                        ? u'\uFEFF' : std::byteswap(u'\uFEFF'));

            std::basic_string_view<char16bom_t>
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
            this->itPos     = this->spnData.data();
        }

        std::optional<cdpt_type>
        Read() noexcept {
            return __impl::decoder<char16bom_t>::decode(
                this->itPos, this->spnData.data() + this->spnData.size(),
                this->endianness);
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
        MemStream(std::span<const char32le_t> spnData, bool bCheckBOM = false) {
            static constexpr char32le_t
                LE_BOM  = (char32le_t)(
                    (std::endian::native == std::endian::little)
                        ? U'\uFEFF' : std::byteswap(U'\uFEFF'));

            std::basic_string_view<char32le_t>
                strvData    = { spnData.data(), spnData.size() };
            if (bCheckBOM) {
                if (strvData.starts_with(LE_BOM))
                    strvData.remove_prefix(1);
                else
                    strvData    = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.data();
        }
    };

    template<>
    class MemStream<char32be_t> : public __impl::MemStream<char32be_t> {
    public:
        MemStream(std::span<const char32be_t> spnData, bool bCheckBOM = false) {
            static constexpr char32be_t
                BE_BOM  = (char32be_t)(
                    (std::endian::native == std::endian::big)
                        ? U'\uFEFF' : std::byteswap(U'\uFEFF'));

            std::basic_string_view<char32be_t>
                strvData    = { spnData.data(), spnData.size() };
            if (bCheckBOM) {
                if (strvData.starts_with(BE_BOM))
                    strvData.remove_prefix(1);
                else
                    strvData    = {};
            }

            this->spnData   = strvData;
            this->itPos     = this->spnData.data();
        }
    };

    template<>
    class MemStream<char32bom_t> : public __impl::MemStream<char32bom_t> {
    public:
        MemStream(std::span<const char32bom_t> spnData) {
            static constexpr char32bom_t
                LE_BOM  = (char32bom_t)(
                    (std::endian::native == std::endian::little)
                        ? U'\uFEFF' : std::byteswap(U'\uFEFF')),
                BE_BOM  = (char32bom_t)(
                    (std::endian::native == std::endian::big)
                        ? U'\uFEFF' : std::byteswap(U'\uFEFF'));

            std::basic_string_view<char32bom_t>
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
            this->itPos     = this->spnData.data();
        }

        std::optional<cdpt_type>
        Read() noexcept {
            return __impl::decoder<char32bom_t>::decode(
                this->itPos, this->spnData.data() + this->spnData.size(),
                this->endianness);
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