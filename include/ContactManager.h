#pragma once

#include "Contact.h"

#include <optional>
#include <set>
#include <string>
#include <vector>

enum class SortField { LastName, FirstName, Phone, Email, Group, Id };

// Хранит список контактов в памяти и выполняет над ним операции
class ContactManager {
public:
    // Добавляет контакт, присваивает ему id.
    int add(Contact contact);

    // Удаляет контакт по id.
    bool remove(int id);

    // Заменяет данные контакта (id сохраняется).
    bool update(int id, Contact newData);

    std::optional<Contact> findById(int id) const;

    // Позиция контакта в списке
    std::optional<std::size_t> indexOf(int id) const;

    // Поиск по подстроке во всех полях
    std::vector<Contact> search(const std::string& query) const;

    // Контакты указанной группы (без учёта регистра)
    std::vector<Contact> filterByGroup(const std::string& group) const;

    // Все непустые названия групп, без повторов и по алфавиту
    std::set<std::string> groups() const;

    // Сортировка без учёта регистра
    void sortBy(SortField field, bool ascending = true);

    const std::vector<Contact>& getAll() const { return contacts_; }
    std::size_t size() const { return contacts_.size(); }
    bool empty() const { return contacts_.empty(); }
    void clear();

    // Используется при загрузке из файла: контакт добавляется с уже имеющимся id
    void addLoaded(const Contact& contact);

    // Используется при отмене удаления: возвращает контакт с его id на прежнее место
    void restore(const Contact& contact, std::size_t position);

private:
    bool phoneExists(const std::string& phone, int exceptId) const;

    std::vector<Contact> contacts_;
    int nextId_ = 1;
};
