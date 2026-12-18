#pragma once

#include "CommandHistory.h"
#include "ContactManager.h"
#include "Storage.h"

#include <string>
#include <vector>

// Консольное меню: читает команды пользователя и вызывает ContactManager / Storage
class ConsoleUI {
public:
    // storage — любое хранилище (FileStorage или CsvStorage): UI работает с ним через базовый класс
    ConsoleUI(ContactManager& manager, Storage& storage);
    void run();

private:
    void showMenu() const;
    void listContacts() const;
    void addContact();
    void editContact();
    void removeContact();
    void searchContacts() const;
    void showGroup() const;
    void sortContacts();
    void undoLast();
    void saveToFile();
    void loadFromFile();
    void exportContacts() const;
    void importContacts();

    // Выполняет команду через историю и печатает ошибку, если она возникла
    bool runCommand(std::unique_ptr<Command> command);

    static void printTable(const std::vector<Contact>& contacts);
    static std::string readLine(const std::string& prompt);
    static int readInt(const std::string& prompt);

    ContactManager& manager_;
    Storage& storage_;
    CommandHistory history_;
    bool unsavedChanges_ = false;
};
