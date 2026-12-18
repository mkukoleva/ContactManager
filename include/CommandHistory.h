#pragma once

#include "Commands.h"

#include <deque>
#include <memory>
#include <string>

// История выполненных команд для отмены действий.
// Команды хранятся через указатель на базовый класс Command,
// поэтому undo() вызывает нужную версию для каждого типа команды (полиморфизм).
class CommandHistory {
public:
    explicit CommandHistory(std::size_t limit = 50) : limit_(limit) {}

    // Выполняет команду и запоминает её. Если команда бросила исключение,
    // она не попадает в историю, а исключение передаётся дальше.
    void execute(std::unique_ptr<Command> command, ContactManager& manager);

    bool canUndo() const { return !done_.empty(); }

    // Отменяет последнюю команду и возвращает её описание.
    // Бросает std::logic_error, если отменять нечего.
    std::string undo(ContactManager& manager);

    void clear() { done_.clear(); }
    std::size_t size() const { return done_.size(); }

private:
    std::deque<std::unique_ptr<Command>> done_;  // последняя команда — в конце
    std::size_t limit_;                          // сколько действий можно отменить
};
