#pragma once
#include <string>

// Один контакт записной книжки
class Contact {
public:
    Contact() = default;
    Contact(std::string firstName, std::string lastName,
            std::string phone, std::string email,
            std::string note = "", std::string group = "");

    int getId() const { return id_; }
    const std::string& getFirstName() const { return firstName_; }
    const std::string& getLastName() const { return lastName_; }
    const std::string& getPhone() const { return phone_; }
    const std::string& getEmail() const { return email_; }
    const std::string& getNote() const { return note_; }
    const std::string& getGroup() const { return group_; }

    void setId(int id) { id_ = id; }
    void setFirstName(const std::string& value) { firstName_ = value; }
    void setLastName(const std::string& value) { lastName_ = value; }
    void setPhone(const std::string& value) { phone_ = value; }
    void setEmail(const std::string& value) { email_ = value; }
    void setNote(const std::string& value) { note_ = value; }
    void setGroup(const std::string& value) { group_ = value; }

    // "Фамилия Имя"
    std::string fullName() const;

    // Есть ли query хотя бы в одном поле (без учёта регистра, в том числе для русских букв)
    bool matches(const std::string& query) const;

private:
    int id_ = 0;
    std::string firstName_;
    std::string lastName_;
    std::string phone_;
    std::string email_;
    std::string note_;
    std::string group_;  // группа: "семья", "работа" и т.п.; может быть пустой
};
