#include <bit>
#include <print>
#include <memory>
#include <string_view>

#include "sample_text.hpp"

using CFile = std::unique_ptr<FILE, decltype(
                [] (FILE* hFile) { if (hFile) fclose(hFile); }
            )>;

static bool
make_utf16_le(std::u16string_view strv) {
    static const char16_t
        LE_BOM  = (std::endian::native == std::endian::little)
            ? u'\uFEFF' : std::byteswap(u'\uFEFF');

    CFile
        fileOut = CFile{fopen("./assets/sample_utf16_le.txt", "w")};
    if (fileOut == nullptr)
        return false;

    fwrite(&LE_BOM, sizeof(LE_BOM), 1, fileOut.get());
    for (char16_t c : strv) {
        if constexpr (std::endian::native != std::endian::little) {
            c   = std::byteswap(c);
        }

        fwrite(&c, sizeof(c), 1, fileOut.get());
    }

    return true;
}

static bool
make_utf16_be(std::u16string_view strv) {
    static const char16_t
        BE_BOM  = (std::endian::native == std::endian::big)
            ? u'\uFEFF' : std::byteswap(u'\uFEFF');

    CFile
        fileOut = CFile{fopen("./assets/sample_utf16_be.txt", "w")};
    if (fileOut == nullptr)
        return false;

    fwrite(&BE_BOM, sizeof(BE_BOM), 1, fileOut.get());
    for (char16_t c : strv) {
        if constexpr (std::endian::native != std::endian::big) {
            c   = std::byteswap(c);
        }

        fwrite(&c, sizeof(c), 1, fileOut.get());
    }

    return true;
}

int main() {
    if (!make_utf16_be(szSampleTextUTF16) || !make_utf16_le(szSampleTextUTF16)) {
        std::print(stderr, "failed to generate samples\n");
        return EXIT_FAILURE;
    }

    std::print("success\n");
    return EXIT_SUCCESS;
}