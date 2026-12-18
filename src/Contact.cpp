#include "Contact.h"
#include "TextUtils.h"

#include <utility>

Contact::Contact(std::string firstName, std::string lastName,
                 std::string phone, std::string email,
                 std::string note, std::string group)
    : firstName_(std::move(firstName)),
      lastName_(std::move(lastName)),
      phone_(std::move(phone)),
      email_(std::move(email)),
      note_(std::move(note)),
      group_(std::move(group)) {}

std::string Contact::fullName() const {
    if (lastName_.empty()) return firstName_;
    if (firstName_.empty()) return lastName_;
    return lastName_ + " " + firstName_;
}

bool Contact::matches(const std::string& query) const {
    if (query.empty()) return true;
    return Text::containsIgnoreCase(firstName_, query) ||
           Text::containsIgnoreCase(lastName_, query) ||
           Text::containsIgnoreCase(phone_, query) ||
           Text::containsIgnoreCase(email_, query) ||
           Text::containsIgnoreCase(note_, query) ||
           Text::containsIgnoreCase(group_, query);
}
