#pragma once
#include <cstdint>
#include <string>

namespace easyps {
struct PkgHeader {
    bool readable = false;
    bool validMagic = false;
    std::uint32_t magic = 0;
    std::uint64_t fileSize = 0;
    std::string error;
};
PkgHeader readPkgHeader(const std::string& path);
}
