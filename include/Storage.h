#pragma once

#include "ContactManager.h"

#include <string>
#include <utility>
#include <vector>

// Абстрактный базовый класс хранилища контактов.
// Наследники (FileStorage, CsvStorage) по-своему реализуют формат файла,
// а остальная программа работает с ними через ссылку или указатель на Storage.
class Storage {
public:
    explicit Storage(std::string path) : path_(std::move(path)) {}
    virtual ~Storage() = default;  // виртуальный деструктор обязателен для удаления через указатель на базовый класс

    // Записывает все контакты в файл. Бросает std::runtime_error при ошибке записи.
    virtual void save(const ContactManager& manager) const = 0;

    // Заменяет содержимое manager данными из файла.
    // Если файла нет — возвращает false и ничего не меняет.
    // Повреждённые записи пропускаются; их количество возвращается через skippedLines.
    virtual bool load(ContactManager& manager, int* skippedLines = nullptr) const = 0;

    // Название формата для сообщений пользователю
    virtual std::string formatName() const = 0;

    const std::string& getPath() const { return path_; }

protected:
    // Общий для всех форматов код: создаёт контакт из полей записи
    // (id, имя, фамилия, телефон, e-mail, заметка[, группа]) и добавляет в target.
    // Возвращает false, если запись некорректна.
    static bool addRecord(const std::vector<std::string>& fields, ContactManager& target);

    std::string path_;
};
