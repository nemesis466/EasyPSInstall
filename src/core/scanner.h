#pragma once
#include <string>
#include <vector>

namespace easyps {
struct PkgFile {
    std::string path;
    std::string name;
    std::string source;
    std::string sizeText;
    unsigned long long sizeBytes = 0;
    bool validHeader = false;
};
class Scanner {
public:
    std::vector<PkgFile> scan() const;
};
}
