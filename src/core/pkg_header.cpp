#include "pkg_header.h"
#include <cstdio>
#include <sys/stat.h>

namespace easyps {
namespace { 
    constexpr std::uint32_t kPkgMagic = 0x7f434e54u;
    constexpr std::uint32_t kPkgTypePS4 = 0x00000001u;
}

PkgHeader readPkgHeader(const std::string& path) {
    PkgHeader result;
    struct stat st {};
    if (::stat(path.c_str(), &st) != 0) {
        result.error = "stat failed";
        return result;
    }
    if (!S_ISREG(st.st_mode) || st.st_size < 0) {
        result.error = "not a regular file";
        return result;
    }
    result.fileSize = static_cast<std::uint64_t>(st.st_size);
    if (result.fileSize < 8) {
        result.error = "file is shorter than PKG header";
        return result;
    }

    FILE* file = std::fopen(path.c_str(), "rb");
    if (!file) {
        result.error = "open failed";
        return result;
    }

    unsigned char bytes[8] = {0};
    const std::size_t count = std::fread(bytes, 1, sizeof(bytes), file);
    std::fclose(file);

    if (count != sizeof(bytes)) {
        result.error = "short read";
        return result;
    }

    result.readable = true;

    result.magic = (static_cast<std::uint32_t>(bytes[0]) << 24) |
                   (static_cast<std::uint32_t>(bytes[1]) << 16) |
                   (static_cast<std::uint32_t>(bytes[2]) << 8) |
                   static_cast<std::uint32_t>(bytes[3]);

    result.validMagic = result.magic == kPkgMagic;
    if (!result.validMagic) {
        result.error = "PKG magic mismatch";
        return result;
    }

    // Вторая 32-битная величина: тип/версия PKG (big-endian)
    const std::uint32_t type = (static_cast<std::uint32_t>(bytes[4]) << 24) |
                               (static_cast<std::uint32_t>(bytes[5]) << 16) |
                               (static_cast<std::uint32_t>(bytes[6]) << 8) |
                               static_cast<std::uint32_t>(bytes[7]);

    if (type != kPkgTypePS4) {
        result.error = "unsupported PKG type (expected PS4 = 0x00000001)";
        // магия верная, но тип не PS4 — считаем невалидным заголовком
        result.validMagic = false;
        return result;
    }

    return result;
}
}
