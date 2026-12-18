#include "CsvStorage.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {

const char* const kHeader = "id,firstName,lastName,phone,email,note,group";
// Метка UTF-8 в начале файла: по ней Excel понимает, что файл в UTF-8, и правильно показывает кириллицу
const std::string kBom = "\xEF\xBB\xBF";

// Заключает поле в кавычки, если в нём есть запятая, кавычка или перевод строки
std::string quote(const std::string& s) {
    if (s.find_first_of(",\"\n\r") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else if (c != '\r') out += c;
    }
    out += '"';
    return out;
}

// Разбирает весь текст CSV на записи. Читать построчно нельзя:
// поле в кавычках может содержать перевод строки.
std::vector<std::vector<std::string>> parseCsv(const std::string& text) {
    std::vector<std::vector<std::string>> records;
    std::vector<std::string> record;
    std::string field;
    bool inQuotes = false;
    bool recordStarted = false;

    for (std::size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == '\r') continue;

        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < text.size() && text[i + 1] == '"') {  // "" внутри кавычек — это одна кавычка
                    field += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                field += c;
            }
        } else if (c == '"') {
            inQuotes = true;
            recordStarted = true;
        } else if (c == ',') {
            record.push_back(field);
            field.clear();
            recordStarted = true;
        } else if (c == '\n') {
            if (recordStarted) {
                record.push_back(field);
                records.push_back(record);
            }
            record.clear();
            field.clear();
            recordStarted = false;
        } else {
            field += c;
            recordStarted = true;
        }
    }
    if (recordStarted) {  // последняя запись без перевода строки в конце
        record.push_back(field);
        records.push_back(record);
    }
    return records;
}

} // namespace

void CsvStorage::save(const ContactManager& manager) const {
    std::ofstream out(path_);
    if (!out) throw std::runtime_error("Не удалось открыть файл для записи: " + path_);

    out << kBom << kHeader << '\n';
    for (const Contact& c : manager.getAll()) {
        out << c.getId() << ','
            << quote(c.getFirstName()) << ','
            << quote(c.getLastName()) << ','
            << quote(c.getPhone()) << ','
            << quote(c.getEmail()) << ','
            << quote(c.getNote()) << ','
            << quote(c.getGroup()) << '\n';
    }
    if (!out) throw std::runtime_error("Ошибка записи в файл: " + path_);
}

bool CsvStorage::load(ContactManager& manager, int* skippedLines) const {
    std::ifstream in(path_);
    if (!in) return false;

    std::stringstream buffer;
    buffer << in.rdbuf();
    std::string text = buffer.str();
    if (text.compare(0, kBom.size(), kBom) == 0) text.erase(0, kBom.size());

    ContactManager loaded;
    int skipped = 0;
    std::vector<std::vector<std::string>> records = parseCsv(text);

    for (std::size_t i = 0; i < records.size(); ++i) {
        if (i == 0 && !records[i].empty() && records[i][0] == "id") continue;  // заголовок
        if (!addRecord(records[i], loaded)) ++skipped;
    }

    manager = std::move(loaded);
    if (skippedLines) *skippedLines = skipped;
    return true;
}
