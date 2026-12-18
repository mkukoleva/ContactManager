#pragma once

#include "Storage.h"

#include <memory>
#include <string>

// Фабрика: по расширению файла создаёт подходящее хранилище.
// ".csv" — CsvStorage, любое другое — FileStorage.
// Вызывающему коду не нужно знать, какой именно класс создан: он работает через Storage.
std::unique_ptr<Storage> createStorage(const std::string& path);
