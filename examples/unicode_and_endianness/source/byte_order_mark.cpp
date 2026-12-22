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

int main() {
    static constexpr std::string_view
        lpSamples[] = {
            "./assets/sample_utf16_be.txt",
            "./assets/sample_utf16_le.txt"
        };

    srand((unsigned)time(nullptr));
    imp::MappedFile
        fileInput   = {lpSamples[rand() % 2]};

    pt::MemStream
        stream      = { fileInput.GetUTF16View() };
    if (!stream) {
        std::print(stderr, "invalid utf16-bom sample\n");
        return EXIT_FAILURE;
    }

    switch (stream.Endianness()) {
    break; case std::endian::little:
        std::print("little-endian\n");

    break; case std::endian::big:
        std::print("big-endian\n");
    }

    if (!pt::Eval(pt::Fn<grammar::eval>(), stream)) {
        std::print(stderr, "parser failed at {}\n", stream.GetPos());
        return EXIT_FAILURE;
    }

    std::print("success\n");
    return EXIT_SUCCESS;
}