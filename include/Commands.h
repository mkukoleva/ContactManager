#pragma once

#include "ContactManager.h"

#include <string>

// Паттерн «Команда»: каждое изменяющее действие — отдельный объект,
// который умеет выполнить себя (execute) и отменить (undo).
// Объект запоминает всё, что нужно для отмены.
class Command {
public:
    virtual ~Command() = default;

    // Выполняет действие. Бросает std::invalid_argument, если действие невозможно.
    virtual void execute(ContactManager& manager) = 0;

    // Возвращает список контактов в состояние до execute
    virtual void undo(ContactManager& manager) = 0;

    // Описание для пользователя, например: добавление контакта «Петров Иван»
    virtual std::string description() const = 0;
};

class AddCommand : public Command {
public:
    explicit AddCommand(Contact contact);

    void execute(ContactManager& manager) override;
    void undo(ContactManager& manager) override;
    std::string description() const override;

    int getId() const { return id_; }  // id, который получил новый контакт

private:
    Contact contact_;
    int id_ = 0;
};

class RemoveCommand : public Command {
public:
    explicit RemoveCommand(int id);

    void execute(ContactManager& manager) override;
    void undo(ContactManager& manager) override;
    std::string description() const override;

private:
    int id_;
    Contact removed_;           // удалённый контакт — чтобы вернуть его при отмене
    std::size_t position_ = 0;  // где он стоял в списке
};

class UpdateCommand : public Command {
public:
    UpdateCommand(int id, Contact newData);

    void execute(ContactManager& manager) override;
    void undo(ContactManager& manager) override;
    std::string description() const override;

private:
    int id_;
    Contact newData_;
    Contact oldData_;  // данные до изменения
};
