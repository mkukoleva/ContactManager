#pragma once

#include <string>

class Contact;

// Проверка корректности данных контакта
namespace Validator {

// Телефон: цифры, пробелы, '+', '-', '(', ')'; '+' только в начале; от 5 до 15 цифр
bool isValidPhone(const std::string& phone);

// E-mail: пустой (необязательное поле) или вида "текст@текст.текст"
bool isValidEmail(const std::string& email);

// Возвращает пустую строку, если контакт корректен, иначе — текст ошибки
std::string validate(const Contact& contact);

}
