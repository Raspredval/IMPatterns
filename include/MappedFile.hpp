#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <span>
#include <string_view>
#include <boost/exception/all.hpp>
#include <boost/interprocess/file_mapping.hpp>
#include <boost/interprocess/mapped_region.hpp>

#include "UTFDecoder.hpp"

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

        template<CharType T>
        std::span<const T>
        GetView() const noexcept {
            return {
                (const T*)this->mview.get_address(),
                this->mview.get_size() / sizeof(T)
            };
        }

    private:
        boost::interprocess::file_mapping
            mfile;
        boost::interprocess::mapped_region
            mview;
    };
}