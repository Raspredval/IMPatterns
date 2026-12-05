#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <span>
#include <string_view>
#include <boost/exception/all.hpp>
#include <boost/interprocess/file_mapping.hpp>
#include <boost/interprocess/mapped_region.hpp>

namespace imp {
    namespace ipc = boost::interprocess;
    class MappedFile {
    public:
        MappedFile(std::string_view strvFilename) {
            try {
                this->mfile     = ipc::file_mapping(
                                    strvFilename.data(), ipc::read_only);
                ipc::offset_t
                    iFileSize   = -1;
                if (this->mfile.get_size(iFileSize)) {
                    this->mview = ipc::mapped_region(
                                    this->mfile, ipc::read_only,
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
                this->mfile     = ipc::file_mapping(
                                    strvFilename.data(), ipc::read_only);
                ipc::offset_t
                    iFileSize   = -1;
                if (this->mfile.get_size(iFileSize)) {
                    this->mview = ipc::mapped_region(
                                    this->mfile, ipc::read_only,
                                    0, (size_t)iFileSize);
                }
            } catch(const boost::exception& err) {
                throw std::runtime_error(
                    boost::diagnostic_information(err, false)
                );
            }
        }
        #endif

        std::span<const char>
        GetView() const noexcept {
            return {
                (const char*)this->mview.get_address(),
                this->mview.get_size()
            };
        }

    private:
        ipc::file_mapping
            mfile;
        ipc::mapped_region
            mview;
    };
}