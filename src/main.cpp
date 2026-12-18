#include "ConsoleUI.h"
#include "ContactManager.h"
#include "StorageFactory.h"

#include <memory>

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Чтобы кириллица корректно выводилась и вводилась в консоли Windows
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // Файл можно передать аргументом командной строки; для .csv будет выбран формат CSV
    std::string path = argc > 1 ? argv[1] : "contacts.txt";

    ContactManager manager;
    std::unique_ptr<Storage> storage = createStorage(path);
    ConsoleUI ui(manager, *storage);
    ui.run();
    return 0;
}
