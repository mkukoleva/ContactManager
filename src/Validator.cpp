#include "Validator.h"
#include "Contact.h"

#include <cctype>

namespace Validator {

bool isValidPhone(const std::string& phone) {
    int digits = 0;
    for (std::size_t i = 0; i < phone.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(phone[i]);
        if (std::isdigit(c)) {
            ++digits;
        } else if (c == '+') {
            if (i != 0) return false;
        } else if (c != ' ' && c != '-' && c != '(' && c != ')') {
            return false;
        }
    }
    return digits >= 5 && digits <= 15;
}

bool isValidEmail(const std::string& email) {
    if (email.empty()) return true;
    if (email.find(' ') != std::string::npos) return false;

    std::size_t at = email.find('@');
    if (at == std::string::npos || at == 0) return false;
    if (email.find('@', at + 1) != std::string::npos) return false;

    std::size_t dot = email.rfind('.');
    return dot != std::string::npos && dot > at + 1 && dot + 1 < email.size();
}

std::string validate(const Contact& contact) {
    if (contact.getFirstName().empty() && contact.getLastName().empty())
        return "Нужно указать имя или фамилию";
    if (!isValidPhone(contact.getPhone()))
        return "Некорректный номер телефона";
    if (!isValidEmail(contact.getEmail()))
        return "Некорректный e-mail";
    return "";
}

} // namespace Validator
