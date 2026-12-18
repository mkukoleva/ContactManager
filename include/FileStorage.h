#pragma once

#include "Storage.h"

// Сохранение и загрузка контактов в текстовый файл.
// Формат: первая строка — заголовок, далее по одному контакту в строке,
// поля разделены ';'. Символы ';', '\' и перевод строки внутри полей экранируются.
class FileStorage : public Storage {
public:
    using Storage::Storage;  // конструктор с путём к файлу берём из базового класса

    void save(const ContactManager& manager) const override;
    bool load(ContactManager& manager, int* skippedLines = nullptr) const override;
    std::string formatName() const override { return "текстовый файл"; }
};
