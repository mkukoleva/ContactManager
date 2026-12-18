#pragma once

#include "Storage.h"

// Сохранение и загрузка контактов в формате CSV (RFC 4180):
// поля разделены запятыми, поле с запятой, кавычкой или переводом строки
// заключается в кавычки, а кавычка внутри поля удваивается.
// Такой файл открывается в Excel, LibreOffice Calc и Google Таблицах.
class CsvStorage : public Storage {
public:
    using Storage::Storage;

    void save(const ContactManager& manager) const override;
    bool load(ContactManager& manager, int* skippedLines = nullptr) const override;
    std::string formatName() const override { return "CSV"; }
};
