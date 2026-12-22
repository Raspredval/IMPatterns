#include <MappedFile.hpp>
#include <Patterns.hpp>
#include <print>

#include "sample_text.hpp"

#define IMP_CHARTYPE    imp::char16be_t
#define IMP_CAPTURETAG  int
#define IMP_USERDATA    int
using pt    = IMP_PATTERNS();

namespace grammar {
    IMP_MAKE_RULE(static eval, (
        pt::Str<szSampleTextUTF32>() >> pt::NoChars()
    ))
}

int main() {
    imp::MappedFile
        fileInput   = {"./assets/sample_utf16_be.txt"};

    pt::MemStream
        stream      = { fileInput.GetUTF16View(), true };
    if (!stream) {
        std::print(stderr, "invalid utf16-be sample\n");
        return EXIT_FAILURE;
    }

    if (!pt::Eval(pt::Fn<grammar::eval>(), stream)) {
        std::print(stderr, "parser failed at {}\n", stream.GetPos());
        return EXIT_FAILURE;
    }

    std::print("success\n");
    return EXIT_SUCCESS;
}