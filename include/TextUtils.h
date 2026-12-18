#pragma once

#include <string>

// Вспомогательные функции для работы с текстом в кодировке UTF-8
namespace Text {

// Переводит строку в нижний регистр: латиницу и русские буквы (включая Ё)
std::string toLower(const std::string& s);

// true, если query встречается в text без учёта регистра
bool containsIgnoreCase(const std::string& text, const std::string& query);

// true, если строки равны без учёта регистра
bool equalsIgnoreCase(const std::string& a, const std::string& b);

}
