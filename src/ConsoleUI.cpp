#include "ConsoleUI.h"
#include "StorageFactory.h"

#include <iostream>
#include <memory>
#include <stdexcept>

namespace {

// Ширина строки в символах (UTF-8: кириллица занимает 2 байта, но 1 позицию на экране)
std::size_t displayWidth(const std::string& s) {
    std::size_t width = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++width;
    return width;
}

std::string pad(const std::string& s, std::size_t width) {
    std::size_t w = displayWidth(s);
    return w >= width ? s + " " : s + std::string(width - w, ' ');
}

bool isYes(const std::string& answer) {
    return answer == "y" || answer == "Y" || answer == "д" || answer == "Д";
}

} // namespace

ConsoleUI::ConsoleUI(ContactManager& manager, Storage& storage)
    : manager_(manager), storage_(storage) {}

void ConsoleUI::run() {
    int skipped = 0;
    if (storage_.load(manager_, &skipped)) {
        std::cout << "Загружено контактов: " << manager_.size()
                  << " (" << storage_.formatName() << " " << storage_.getPath() << ")\n";
        if (skipped > 0)
            std::cout << "Пропущено повреждённых записей: " << skipped << '\n';
    }

    while (true) {
        showMenu();
        int choice = readInt("Выберите пункт: ");
        std::cout << '\n';
        switch (choice) {
            case 1: listContacts(); break;
            case 2: addContact(); break;
            case 3: editContact(); break;
            case 4: removeContact(); break;
            case 5: searchContacts(); break;
            case 6: showGroup(); break;
            case 7: sortContacts(); break;
            case 8: undoLast(); break;
            case 9: saveToFile(); break;
            case 10: loadFromFile(); break;
            case 11: exportContacts(); break;
            case 12: importContacts(); break;
            case 0:
                if (unsavedChanges_ && isYes(readLine("Есть несохранённые изменения. Сохранить? (y/n): ")))
                    saveToFile();
                std::cout << "До свидания!\n";
                return;
            default:
                std::cout << "Нет такого пункта меню.\n";
        }
        if (std::cin.eof()) return;
    }
}

void ConsoleUI::showMenu() const {
    std::cout << "\n========== Менеджер контактов ==========\n"
              << " 1. Показать все контакты\n"
              << " 2. Добавить контакт\n"
              << " 3. Изменить контакт\n"
              << " 4. Удалить контакт\n"
              << " 5. Поиск\n"
              << " 6. Контакты группы\n"
              << " 7. Сортировка\n"
              << " 8. Отменить последнее действие\n"
              << " 9. Сохранить\n"
              << "10. Загрузить заново из файла\n"
              << "11. Экспорт в файл (.csv или .txt)\n"
              << "12. Импорт из файла (.csv или .txt)\n"
              << " 0. Выход\n"
              << "========================================\n";
}

void ConsoleUI::listContacts() const {
    if (manager_.empty()) {
        std::cout << "Список контактов пуст.\n";
        return;
    }
    printTable(manager_.getAll());
}

bool ConsoleUI::runCommand(std::unique_ptr<Command> command) {
    try {
        history_.execute(std::move(command), manager_);
        unsavedChanges_ = true;
        return true;
    } catch (const std::invalid_argument& e) {
        std::cout << "Ошибка: " << e.what() << '\n';
        return false;
    }
}

void ConsoleUI::addContact() {
    // Поля читаются по очереди в переменные: порядок вычисления аргументов функции в C++ не определён
    std::string firstName = readLine("Имя: ");
    std::string lastName = readLine("Фамилия: ");
    std::string phone = readLine("Телефон: ");
    std::string email = readLine("E-mail (можно пропустить): ");
    std::string note = readLine("Заметка (можно пропустить): ");
    std::string group = readLine("Группа (можно пропустить): ");

    auto command = std::make_unique<AddCommand>(Contact(firstName, lastName, phone, email, note, group));
    AddCommand* added = command.get();  // объект останется жить в истории команд
    if (runCommand(std::move(command)))
        std::cout << "Контакт добавлен, id = " << added->getId() << '\n';
}

void ConsoleUI::editContact() {
    int id = readInt("id контакта: ");
    std::optional<Contact> old = manager_.findById(id);
    if (!old) {
        std::cout << "Контакт с id " << id << " не найден.\n";
        return;
    }

    std::cout << "Введите новые значения (Enter — оставить как есть)\n";
    auto ask = [](const std::string& label, const std::string& current) {
        std::string value = readLine(label + " [" + current + "]: ");
        return value.empty() ? current : value;
    };

    std::string firstName = ask("Имя", old->getFirstName());
    std::string lastName = ask("Фамилия", old->getLastName());
    std::string phone = ask("Телефон", old->getPhone());
    std::string email = ask("E-mail", old->getEmail());
    std::string note = ask("Заметка", old->getNote());
    std::string group = ask("Группа", old->getGroup());

    Contact c(firstName, lastName, phone, email, note, group);
    if (runCommand(std::make_unique<UpdateCommand>(id, c)))
        std::cout << "Контакт изменён.\n";
}

void ConsoleUI::removeContact() {
    int id = readInt("id контакта: ");
    if (runCommand(std::make_unique<RemoveCommand>(id)))
        std::cout << "Контакт удалён. Отменить удаление можно пунктом 8.\n";
}

void ConsoleUI::searchContacts() const {
    std::string query = readLine("Строка для поиска: ");
    std::vector<Contact> found = manager_.search(query);
    if (found.empty()) {
        std::cout << "Ничего не найдено.\n";
        return;
    }
    std::cout << "Найдено: " << found.size() << '\n';
    printTable(found);
}

void ConsoleUI::showGroup() const {
    std::set<std::string> groups = manager_.groups();
    if (groups.empty()) {
        std::cout << "Ни у одного контакта не указана группа.\n";
        return;
    }
    std::cout << "Группы:";
    for (const std::string& g : groups) std::cout << " [" << g << "]";
    std::cout << '\n';

    std::string group = readLine("Название группы: ");
    std::vector<Contact> found = manager_.filterByGroup(group);
    if (found.empty()) {
        std::cout << "В группе нет контактов.\n";
        return;
    }
    printTable(found);
}

void ConsoleUI::sortContacts() {
    std::cout << "Сортировать по: 1 — фамилии, 2 — имени, 3 — телефону, 4 — e-mail, 5 — группе, 6 — id\n";
    int field = readInt("Поле: ");
    SortField sf;
    switch (field) {
        case 1: sf = SortField::LastName; break;
        case 2: sf = SortField::FirstName; break;
        case 3: sf = SortField::Phone; break;
        case 4: sf = SortField::Email; break;
        case 5: sf = SortField::Group; break;
        case 6: sf = SortField::Id; break;
        default:
            std::cout << "Неверный выбор.\n";
            return;
    }
    int order = readInt("Порядок: 1 — по возрастанию, 2 — по убыванию: ");
    manager_.sortBy(sf, order != 2);
    unsavedChanges_ = true;
    listContacts();
}

void ConsoleUI::undoLast() {
    if (!history_.canUndo()) {
        std::cout << "Нечего отменять.\n";
        return;
    }
    std::string what = history_.undo(manager_);
    unsavedChanges_ = true;
    std::cout << "Отменено: " << what << '\n';
}

void ConsoleUI::saveToFile() {
    try {
        storage_.save(manager_);
        unsavedChanges_ = false;
        std::cout << "Сохранено в " << storage_.getPath() << '\n';
    } catch (const std::runtime_error& e) {
        std::cout << "Ошибка: " << e.what() << '\n';
    }
}

void ConsoleUI::loadFromFile() {
    if (unsavedChanges_ && !isYes(readLine("Несохранённые изменения пропадут. Продолжить? (y/n): ")))
        return;

    int skipped = 0;
    if (!storage_.load(manager_, &skipped)) {
        std::cout << "Файл " << storage_.getPath() << " не найден.\n";
        return;
    }
    history_.clear();  // после загрузки старые действия отменять уже нельзя
    unsavedChanges_ = false;
    std::cout << "Загружено контактов: " << manager_.size() << '\n';
    if (skipped > 0) std::cout << "Пропущено повреждённых записей: " << skipped << '\n';
}

void ConsoleUI::exportContacts() const {
    std::string path = readLine("Имя файла для экспорта (например, contacts.csv): ");
    if (path.empty()) {
        std::cout << "Имя файла не указано.\n";
        return;
    }
    try {
        // Фабрика выбирает класс по расширению, а save вызывается через указатель на базовый класс
        std::unique_ptr<Storage> target = createStorage(path);
        target->save(manager_);
        std::cout << "Экспортировано контактов: " << manager_.size()
                  << " (" << target->formatName() << " " << path << ")\n";
    } catch (const std::runtime_error& e) {
        std::cout << "Ошибка: " << e.what() << '\n';
    }
}

void ConsoleUI::importContacts() {
    std::string path = readLine("Файл для импорта (например, contacts.csv): ");
    if (path.empty()) {
        std::cout << "Имя файла не указано.\n";
        return;
    }
    std::unique_ptr<Storage> source = createStorage(path);

    ContactManager imported;
    int skipped = 0;
    if (!source->load(imported, &skipped)) {
        std::cout << "Файл " << path << " не найден.\n";
        return;
    }

    // Импортированные контакты добавляются к текущим через add():
    // они получают новые id и проходят ту же проверку, что и при ручном вводе
    int added = 0;
    int rejected = skipped;
    for (const Contact& c : imported.getAll()) {
        try {
            manager_.add(c);
            ++added;
        } catch (const std::invalid_argument&) {
            ++rejected;
        }
    }

    if (added > 0) {
        unsavedChanges_ = true;
        history_.clear();  // импорт не отменяется, поэтому и более ранние действия отменять уже нельзя
    }
    std::cout << "Импортировано контактов: " << added << '\n';
    if (rejected > 0)
        std::cout << "Пропущено (повторяющийся телефон или ошибка в данных): " << rejected << '\n';
}

void ConsoleUI::printTable(const std::vector<Contact>& contacts) {
    std::cout << pad("id", 5) << pad("Фамилия Имя", 24) << pad("Телефон", 19)
              << pad("E-mail", 24) << pad("Группа", 12) << "Заметка\n"
              << std::string(100, '-') << '\n';
    for (const Contact& c : contacts) {
        std::cout << pad(std::to_string(c.getId()), 5) << pad(c.fullName(), 24)
                  << pad(c.getPhone(), 19) << pad(c.getEmail(), 24)
                  << pad(c.getGroup(), 12) << c.getNote() << '\n';
    }
}

std::string ConsoleUI::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    // убираем пробелы по краям
    std::size_t begin = line.find_first_not_of(" \t\r");
    std::size_t end = line.find_last_not_of(" \t\r");
    return begin == std::string::npos ? "" : line.substr(begin, end - begin + 1);
}

int ConsoleUI::readInt(const std::string& prompt) {
    while (true) {
        std::string line = readLine(prompt);
        if (std::cin.eof()) return 0;
        try {
            std::size_t pos = 0;
            int value = std::stoi(line, &pos);
            if (pos == line.size()) return value;
        } catch (const std::exception&) {
        }
        std::cout << "Введите целое число.\n";
    }
}
