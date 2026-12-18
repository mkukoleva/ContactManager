#include "FileStorage.h"

#include <fstream>
#include <stdexcept>
#include <vector>

namespace {

const char* const kHeader = "id;firstName;lastName;phone;email;note;group";

std::string escape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case ';':  out += "\\;";  break;
            case '\n': out += "\\n";  break;
            case '\r': break;
            default:   out += c;
        }
    }
    return out;
}

// Разбивает строку по ';' с учётом экранирования
std::vector<std::string> splitEscaped(const std::string& line) {
    std::vector<std::string> fields(1);
    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '\\' && i + 1 < line.size()) {
            char next = line[++i];
            fields.back() += (next == 'n') ? '\n' : next;
        } else if (c == ';') {
            fields.emplace_back();
        } else if (c != '\r') {
            fields.back() += c;
        }
    }
    return fields;
}

} // namespace

void FileStorage::save(const ContactManager& manager) const {
    std::ofstream out(path_);
    if (!out) throw std::runtime_error("Не удалось открыть файл для записи: " + path_);

    out << kHeader << '\n';
    for (const Contact& c : manager.getAll()) {
        out << c.getId() << ';'
            << escape(c.getFirstName()) << ';'
            << escape(c.getLastName()) << ';'
            << escape(c.getPhone()) << ';'
            << escape(c.getEmail()) << ';'
            << escape(c.getNote()) << ';'
            << escape(c.getGroup()) << '\n';
    }
    if (!out) throw std::runtime_error("Ошибка записи в файл: " + path_);
}

bool FileStorage::load(ContactManager& manager, int* skippedLines) const {
    std::ifstream in(path_);
    if (!in) return false;

    ContactManager loaded;
    int skipped = 0;
    std::string line;
    bool first = true;

    while (std::getline(in, line)) {
        if (first) {
            first = false;
            if (line.rfind("id;", 0) == 0) continue; // заголовок
        }
        if (line.empty() || line == "\r") continue;

        if (!addRecord(splitEscaped(line), loaded)) ++skipped;
    }

    manager = std::move(loaded);
    if (skippedLines) *skippedLines = skipped;
    return true;
}
