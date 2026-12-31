#include "scanner.h"
#include "pkg_header.h"

#include <dirent.h>
#include <sys/stat.h>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

namespace easyps {
namespace {
bool hasPkgExtension(const std::string& name) {
    if (name.size() < 4) return false;
    std::string ext = name.substr(name.size() - 4);
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".pkg";
}

std::string humanSize(unsigned long long bytes) {
    static const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    unsigned int unit = 0;
    while (value >= 1024.0 && unit < 4) { value /= 1024.0; ++unit; }
    char buffer[48];
    std::snprintf(buffer, sizeof(buffer), "%.1f %s", value, units[unit]);
    return buffer;
}

void scanDirectory(const std::string& directory, const std::string& source,
                   std::vector<PkgFile>& output) {
    DIR* dir = ::opendir(directory.c_str());
    if (!dir) return;

    while (dirent* entry = ::readdir(dir)) {
        if (entry->d_name[0] == '.') continue;

        const std::string name(entry->d_name);
        const std::string path = directory + "/" + name;

        struct stat st {};
        if (::stat(path.c_str(), &st) != 0) continue;

        if (S_ISDIR(st.st_mode)) {
            scanDirectory(path, source, output);
            continue;
        }

        if (!S_ISREG(st.st_mode)) continue;
        if (!hasPkgExtension(name)) continue;
        if (st.st_size < 0) continue;

        PkgFile item;
        item.path = path;
        item.name = name;
        item.source = source;
        item.sizeBytes = static_cast<unsigned long long>(st.st_size);
        item.sizeText = humanSize(item.sizeBytes);
        item.validHeader = readPkgHeader(path).validMagic;
        output.push_back(item);
    }

    ::closedir(dir);
}
}

std::vector<PkgFile> Scanner::scan() const {
    std::vector<PkgFile> result;
    scanDirectory("/mnt/usb0", "USB0", result);
    scanDirectory("/mnt/usb1", "USB1", result);
    scanDirectory("/mnt/usb2", "USB2", result);
    scanDirectory("/mnt/usb3", "USB3", result);
    scanDirectory("/mnt/ext0", "EXT0", result);
    scanDirectory("/mnt/ext1", "EXT1", result);
    scanDirectory("/data/pkg", "HDD", result);
    std::sort(result.begin(), result.end(),
        [](const PkgFile& a, const PkgFile& b) { return a.name < b.name; });
    return result;
}
}
