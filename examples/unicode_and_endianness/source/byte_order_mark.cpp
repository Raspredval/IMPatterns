#include <MappedFile.hpp>
#include <Patterns.hpp>
#include <print>

#include "sample_text.hpp"

#define IMP_CHARTYPE    imp::char16bom_t
#define IMP_CAPTURETAG  int
#define IMP_USERDATA    int
using pt    = IMP_PATTERNS();

namespace grammar {
    IMP_MAKE_RULE(static eval, (
        pt::Str<szSampleTextUTF32>() >> pt::NoChars()
    ))
}

static void
tryEvalFile(std::string_view strvFilename) {
    imp::MappedFile
        fileInput   = {strvFilename};

    pt::MemStream
        stream      = { fileInput.GetView<imp::char16bom_t>() };
    if (!stream)
        throw std::runtime_error("invalid utf16-bom sample");

    switch (stream.Endianness()) {
    break; case imp::Endian::Little:
        std::print("little-endian:\n");

    break; case imp::Endian::Big:
        std::print("big-endian:\n");

    break; default:
        std::unreachable();
    }

    if (!pt::Eval(pt::Fn<grammar::eval>(), stream)) {
        throw std::runtime_error(
            std::format("parser failed at {}", stream.GetPos()));
    }

    std::print("\tok\n");
}

int main() {
    try {
        tryEvalFile("./assets/sample_utf16_be.txt");
        tryEvalFile("./assets/sample_utf16_le.txt");

        std::print("success\n");
        return EXIT_SUCCESS;
    } catch (const std::exception& err) {
        std::print(stderr, "error: {}\n", err.what());
        return EXIT_FAILURE;
    }
}