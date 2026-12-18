#include "Commands.h"

#include <stdexcept>
#include <utility>

namespace {

std::string notFound(int id) {
    return "Контакт с id " + std::to_string(id) + " не найден";
}

std::string quoted(const std::string& name) {
    return "«" + name + "»";
}

} // namespace

// ---------- AddCommand ----------

AddCommand::AddCommand(Contact contact) : contact_(std::move(contact)) {}

void AddCommand::execute(ContactManager& manager) {
    id_ = manager.add(contact_);
}

void AddCommand::undo(ContactManager& manager) {
    manager.remove(id_);
}

std::string AddCommand::description() const {
    return "добавление контакта " + quoted(contact_.fullName());
}

// ---------- RemoveCommand ----------

RemoveCommand::RemoveCommand(int id) : id_(id) {}

void RemoveCommand::execute(ContactManager& manager) {
    std::optional<std::size_t> position = manager.indexOf(id_);
    if (!position) throw std::invalid_argument(notFound(id_));

    removed_ = manager.getAll()[*position];
    position_ = *position;
    manager.remove(id_);
}

void RemoveCommand::undo(ContactManager& manager) {
    manager.restore(removed_, position_);
}

std::string RemoveCommand::description() const {
    return "удаление контакта " + quoted(removed_.fullName());
}

// ---------- UpdateCommand ----------

UpdateCommand::UpdateCommand(int id, Contact newData) : id_(id), newData_(std::move(newData)) {}

void UpdateCommand::execute(ContactManager& manager) {
    std::optional<Contact> old = manager.findById(id_);
    if (!old) throw std::invalid_argument(notFound(id_));

    oldData_ = *old;
    manager.update(id_, newData_);  // бросит исключение, если новые данные некорректны
}

void UpdateCommand::undo(ContactManager& manager) {
    manager.update(id_, oldData_);
}

std::string UpdateCommand::description() const {
    return "изменение контакта " + quoted(oldData_.fullName());
}
