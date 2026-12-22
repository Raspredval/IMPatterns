#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <span>
#include <string_view>
#include <boost/exception/all.hpp>
#include <boost/interprocess/file_mapping.hpp>
#include <boost/interprocess/mapped_region.hpp>

namespace imp {
    class MappedFile {
    public:
        MappedFile(std::string_view strvFilename) {
            try {
                this->mfile     = boost::interprocess::file_mapping(
                                    strvFilename.data(), boost::interprocess::read_only);
                boost::interprocess::offset_t
                    iFileSize   = -1;
                if (this->mfile.get_size(iFileSize)) {
                    this->mview = boost::interprocess::mapped_region(
                                    this->mfile, boost::interprocess::read_only,
                                    0, (size_t)iFileSize);
                }
            } catch(const boost::exception& err) {
                throw std::runtime_error(
                    boost::diagnostic_information(err, false)
                );
            }
        }

        #ifdef _WIN32
        MappedFile(std::wstring_view strvFilename) {
            try {
                this->mfile     = boost::interprocess::file_mapping(
                                    strvFilename.data(), boost::interprocess::read_only);
                boost::interprocess::offset_t
                    iFileSize   = -1;
                if (this->mfile.get_size(iFileSize)) {
                    this->mview = boost::interprocess::mapped_region(
                                    this->mfile, boost::interprocess::read_only,
                                    0, (size_t)iFileSize);
                }
            } catch(const boost::exception& err) {
                throw std::runtime_error(
                    boost::diagnostic_information(err, false)
                );
            }
        }
        #endif

        std::span<const std::byte>
        GetView() const noexcept {
            return {
                (const std::byte*)this->mview.get_address(),
                this->mview.get_size()
            };
        }

        std::span<const char>
        GetASCIIView() const noexcept {
            return {
                (const char*)this->mview.get_address(),
                this->mview.get_size()
            };
        }

        std::span<const char8_t>
        GetUTF8View() const noexcept {
            return {
                (const char8_t*)this->mview.get_address(),
                this->mview.get_size()
            };
        }

        std::span<const char16_t>
        GetUTF16LEView() const noexcept {
            static constexpr char16_t
                LE_BOM  = (std::endian::native == std::endian::little)
                    ? u'\uFEFF' : std::byteswap(u'\uFEFF');

            std::u16string_view
                strvData = {
                    (const char16_t*)this->mview.get_address(),
                    this->mview.get_size() / sizeof(char16_t)
                };

            if (strvData.starts_with(LE_BOM))
                strvData.remove_prefix(1);
            else
                strvData = {};

            return strvData;
        }

        std::span<const char16_t>
        GetUTF16BEView() const noexcept {
            static constexpr char16_t
                BE_BOM  = (std::endian::native == std::endian::big)
                    ? u'\uFEFF' : std::byteswap(u'\uFEFF');

            std::u16string_view
                strvData = {
                    (const char16_t*)this->mview.get_address(),
                    this->mview.get_size() / sizeof(char16_t)
                };

            if (strvData.starts_with(BE_BOM))
                strvData.remove_prefix(1);
            else
                strvData = {};

            return strvData;
        }

        std::span<const char16_t>
        GetUTF16View() const noexcept {
            return {
                (const char16_t*)this->mview.get_address(),
                this->mview.get_size() / sizeof(char16_t)
            };
        }

        std::span<const char32_t>
        GetUTF32LEView() const noexcept {
            static constexpr char32_t
                LE_BOM  = (std::endian::native == std::endian::little)
                    ? U'\uFEFF' : std::byteswap(U'\uFEFF');

            std::u32string_view
                strvData = {
                    (const char32_t*)this->mview.get_address(),
                    this->mview.get_size() / sizeof(char32_t)
                };

            if (strvData.starts_with(LE_BOM))
                strvData.remove_prefix(1);
            else
                strvData = {};

            return strvData;
        }

        std::span<const char32_t>
        GetUTF32BEView() const noexcept {
            static constexpr char32_t
                BE_BOM  = (std::endian::native == std::endian::big)
                    ? U'\uFEFF' : std::byteswap(U'\uFEFF');

            std::u32string_view
                strvData = {
                    (const char32_t*)this->mview.get_address(),
                    this->mview.get_size() / sizeof(char32_t)
                };

            if (strvData.starts_with(BE_BOM))
                strvData.remove_prefix(1);
            else
                strvData = {};

            return strvData;
        }

        std::span<const char32_t>
        GetUTF32View() const noexcept {
            return {
                (const char32_t*)this->mview.get_address(),
                this->mview.get_size() / sizeof(char32_t)
            };
        }

    private:
        boost::interprocess::file_mapping
            mfile;
        boost::interprocess::mapped_region
            mview;
    };
}