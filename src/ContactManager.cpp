#include "ContactManager.h"
#include "TextUtils.h"
#include "Validator.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {

// Телефон без пробелов, скобок и дефисов — чтобы "+7 (900) 1" и "+79001" считались одинаковыми
std::string normalizePhone(const std::string& phone) {
    std::string result;
    for (char c : phone)
        if ((c >= '0' && c <= '9') || c == '+') result += c;
    return result;
}

} // namespace

int ContactManager::add(Contact contact) {
    std::string error = Validator::validate(contact);
    if (!error.empty()) throw std::invalid_argument(error);
    if (phoneExists(contact.getPhone(), 0))
        throw std::invalid_argument("Контакт с таким телефоном уже существует");

    contact.setId(nextId_++);
    contacts_.push_back(std::move(contact));
    return contacts_.back().getId();
}

bool ContactManager::remove(int id) {
    auto it = std::find_if(contacts_.begin(), contacts_.end(),
                           [id](const Contact& c) { return c.getId() == id; });
    if (it == contacts_.end()) return false;
    contacts_.erase(it);
    return true;
}

bool ContactManager::update(int id, Contact newData) {
    auto it = std::find_if(contacts_.begin(), contacts_.end(),
                           [id](const Contact& c) { return c.getId() == id; });
    if (it == contacts_.end()) return false;

    std::string error = Validator::validate(newData);
    if (!error.empty()) throw std::invalid_argument(error);
    if (phoneExists(newData.getPhone(), id))
        throw std::invalid_argument("Контакт с таким телефоном уже существует");

    newData.setId(id);
    *it = std::move(newData);
    return true;
}

std::optional<Contact> ContactManager::findById(int id) const {
    for (const Contact& c : contacts_)
        if (c.getId() == id) return c;
    return std::nullopt;
}

std::optional<std::size_t> ContactManager::indexOf(int id) const {
    for (std::size_t i = 0; i < contacts_.size(); ++i)
        if (contacts_[i].getId() == id) return i;
    return std::nullopt;
}

std::vector<Contact> ContactManager::search(const std::string& query) const {
    std::vector<Contact> result;
    std::copy_if(contacts_.begin(), contacts_.end(), std::back_inserter(result),
                 [&query](const Contact& c) { return c.matches(query); });
    return result;
}

std::vector<Contact> ContactManager::filterByGroup(const std::string& group) const {
    std::vector<Contact> result;
    std::copy_if(contacts_.begin(), contacts_.end(), std::back_inserter(result),
                 [&group](const Contact& c) { return Text::equalsIgnoreCase(c.getGroup(), group); });
    return result;
}

std::set<std::string> ContactManager::groups() const {
    std::set<std::string> result;  // set сам убирает повторы и хранит элементы упорядоченными
    for (const Contact& c : contacts_)
        if (!c.getGroup().empty()) result.insert(c.getGroup());
    return result;
}

void ContactManager::sortBy(SortField field, bool ascending) {
    auto key = [field](const Contact& c) -> std::string {
        switch (field) {
            case SortField::FirstName: return Text::toLower(c.getFirstName());
            case SortField::Phone: return normalizePhone(c.getPhone());
            case SortField::Email: return Text::toLower(c.getEmail());
            case SortField::Group: return Text::toLower(c.getGroup());
            case SortField::LastName: return Text::toLower(c.getLastName());
            case SortField::Id: break;
        }
        return "";
    };

    std::stable_sort(contacts_.begin(), contacts_.end(),
                     [&](const Contact& a, const Contact& b) {
                         bool less = (field == SortField::Id) ? a.getId() < b.getId()
                                                              : key(a) < key(b);
                         bool greater = (field == SortField::Id) ? b.getId() < a.getId()
                                                                 : key(b) < key(a);
                         return ascending ? less : greater;
                     });
}

void ContactManager::clear() {
    contacts_.clear();
    nextId_ = 1;
}

void ContactManager::addLoaded(const Contact& contact) {
    contacts_.push_back(contact);
    nextId_ = std::max(nextId_, contact.getId() + 1);
}

void ContactManager::restore(const Contact& contact, std::size_t position) {
    position = std::min(position, contacts_.size());
    contacts_.insert(contacts_.begin() + static_cast<std::ptrdiff_t>(position), contact);
    nextId_ = std::max(nextId_, contact.getId() + 1);
}

bool ContactManager::phoneExists(const std::string& phone, int exceptId) const {
    std::string normalized = normalizePhone(phone);
    return std::any_of(contacts_.begin(), contacts_.end(), [&](const Contact& c) {
        return c.getId() != exceptId && normalizePhone(c.getPhone()) == normalized;
    });
}
