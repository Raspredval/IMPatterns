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
    try {
        imp::MappedFile
            fileInput   = {"./assets/sample_utf16_be.txt"};

        pt::MemStream
            stream      = { fileInput.GetView<imp::char16be_t>(), true };
        if (!stream)
            throw std::runtime_error("invalid utf16-be sample");

        if (!pt::Eval(pt::Fn<grammar::eval>(), stream)) {
            throw std::runtime_error(
                std::format("parser failed at {}\n", stream.GetPos()));
        }

        std::print("success\n");
        return EXIT_SUCCESS;
    } catch (const std::exception& err) {
        std::print(stderr, "error: {}\n", err.what());
        return EXIT_FAILURE;
    }
}