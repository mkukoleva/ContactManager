#include "StorageFactory.h"
#include "CsvStorage.h"
#include "FileStorage.h"
#include "TextUtils.h"

namespace {

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() &&
           s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

} // namespace

std::unique_ptr<Storage> createStorage(const std::string& path) {
    if (endsWith(Text::toLower(path), ".csv"))
        return std::make_unique<CsvStorage>(path);
    return std::make_unique<FileStorage>(path);
}
