// Модульные тесты на GoogleTest
#include "CommandHistory.h"
#include "ContactManager.h"
#include "CsvStorage.h"
#include "FileStorage.h"
#include "StorageFactory.h"
#include "TextUtils.h"
#include "Validator.h"

#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Validator
// ---------------------------------------------------------------------------

TEST(ValidatorTest, AcceptsCorrectPhones) {
    EXPECT_TRUE(Validator::isValidPhone("+7 (900) 123-45-67"));
    EXPECT_TRUE(Validator::isValidPhone("89001234567"));
    EXPECT_TRUE(Validator::isValidPhone("12345"));
}

TEST(ValidatorTest, RejectsIncorrectPhones) {
    EXPECT_FALSE(Validator::isValidPhone(""));
    EXPECT_FALSE(Validator::isValidPhone("12"));                // слишком короткий
    EXPECT_FALSE(Validator::isValidPhone("1234567890123456"));  // слишком длинный
    EXPECT_FALSE(Validator::isValidPhone("8900abc"));           // буквы
    EXPECT_FALSE(Validator::isValidPhone("8+900123"));          // '+' не в начале
}

TEST(ValidatorTest, AcceptsCorrectEmails) {
    EXPECT_TRUE(Validator::isValidEmail(""));  // поле необязательное
    EXPECT_TRUE(Validator::isValidEmail("ivan@mail.ru"));
    EXPECT_TRUE(Validator::isValidEmail("i.petrov@study.university.ru"));
}

TEST(ValidatorTest, RejectsIncorrectEmails) {
    EXPECT_FALSE(Validator::isValidEmail("ivanmail.ru"));
    EXPECT_FALSE(Validator::isValidEmail("ivan@mail"));
    EXPECT_FALSE(Validator::isValidEmail("@mail.ru"));
    EXPECT_FALSE(Validator::isValidEmail("ivan@@mail.ru"));
    EXPECT_FALSE(Validator::isValidEmail("iv an@mail.ru"));
    EXPECT_FALSE(Validator::isValidEmail("ivan@mail."));
}

TEST(ValidatorTest, ValidateWholeContact) {
    EXPECT_EQ(Validator::validate(Contact("Ivan", "", "12345", "")), "");
    EXPECT_EQ(Validator::validate(Contact("", "Petrov", "12345", "")), "");
    EXPECT_NE(Validator::validate(Contact("", "", "12345", "")), "");
    EXPECT_NE(Validator::validate(Contact("Ivan", "", "12", "")), "");
    EXPECT_NE(Validator::validate(Contact("Ivan", "", "12345", "bad")), "");
}

// ---------------------------------------------------------------------------
// Contact
// ---------------------------------------------------------------------------

TEST(ContactTest, FullName) {
    EXPECT_EQ(Contact("Ivan", "Petrov", "", "").fullName(), "Petrov Ivan");
    EXPECT_EQ(Contact("Ivan", "", "", "").fullName(), "Ivan");
    EXPECT_EQ(Contact("", "Petrov", "", "").fullName(), "Petrov");
}

TEST(ContactTest, MatchesAnyFieldIgnoringCase) {
    Contact c("Ivan", "Petrov", "+79001112233", "ivan@mail.ru", "work");
    EXPECT_TRUE(c.matches("petr"));
    EXPECT_TRUE(c.matches("IVAN"));
    EXPECT_TRUE(c.matches("900111"));
    EXPECT_TRUE(c.matches("mail.ru"));
    EXPECT_TRUE(c.matches("WORK"));
    EXPECT_TRUE(c.matches(""));
    EXPECT_FALSE(c.matches("family"));
}

// ---------------------------------------------------------------------------
// ContactManager — фикстура с тремя контактами
// ---------------------------------------------------------------------------

class ContactManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        ivan = manager.add(Contact("Ivan", "Petrov", "300000", "ivan@mail.ru", "work"));
        anna = manager.add(Contact("Anna", "Smirnova", "100000", "anna@ya.ru", "family"));
        boris = manager.add(Contact("Boris", "Abramov", "200000", "", "work"));
    }

    ContactManager manager;
    int ivan = 0, anna = 0, boris = 0;
};

TEST(ContactManagerEmptyTest, NewManagerIsEmpty) {
    ContactManager m;
    EXPECT_TRUE(m.empty());
    EXPECT_EQ(m.size(), 0u);
    EXPECT_TRUE(m.search("").empty());
}

TEST_F(ContactManagerTest, AddAssignsSequentialIds) {
    EXPECT_EQ(ivan, 1);
    EXPECT_EQ(anna, 2);
    EXPECT_EQ(boris, 3);
    EXPECT_EQ(manager.size(), 3u);
}

TEST_F(ContactManagerTest, AddRejectsInvalidContacts) {
    EXPECT_THROW(manager.add(Contact("", "", "555555", "")), std::invalid_argument);
    EXPECT_THROW(manager.add(Contact("A", "", "abc", "")), std::invalid_argument);
    EXPECT_THROW(manager.add(Contact("A", "", "555555", "wrong")), std::invalid_argument);
    EXPECT_EQ(manager.size(), 3u);
}

TEST_F(ContactManagerTest, AddRejectsDuplicatePhoneWithDifferentFormatting) {
    manager.add(Contact("Petr", "", "+7 900 111-22-33", ""));
    EXPECT_THROW(manager.add(Contact("X", "", "+79001112233", "")), std::invalid_argument);
    EXPECT_THROW(manager.add(Contact("X", "", "+7 (900) 111 22 33", "")), std::invalid_argument);
}

TEST_F(ContactManagerTest, FindById) {
    auto found = manager.findById(anna);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->getFirstName(), "Anna");
    EXPECT_FALSE(manager.findById(100).has_value());
}

TEST_F(ContactManagerTest, RemoveExistingAndMissing) {
    EXPECT_TRUE(manager.remove(ivan));
    EXPECT_FALSE(manager.remove(ivan));
    EXPECT_FALSE(manager.findById(ivan).has_value());
    EXPECT_EQ(manager.size(), 2u);
}

TEST_F(ContactManagerTest, IdsAreNotReusedAfterRemove) {
    manager.remove(boris);
    EXPECT_EQ(manager.add(Contact("New", "", "777777", "")), 4);
}

TEST_F(ContactManagerTest, UpdateChangesDataAndKeepsId) {
    ASSERT_TRUE(manager.update(anna, Contact("Anna", "Ivanova", "100000", "anna@gmail.com")));
    auto updated = manager.findById(anna);
    ASSERT_TRUE(updated.has_value());
    EXPECT_EQ(updated->getId(), anna);
    EXPECT_EQ(updated->getLastName(), "Ivanova");
    EXPECT_EQ(updated->getEmail(), "anna@gmail.com");
}

TEST_F(ContactManagerTest, UpdateMissingReturnsFalse) {
    EXPECT_FALSE(manager.update(100, Contact("A", "B", "12345", "")));
}

TEST_F(ContactManagerTest, UpdateRejectsInvalidDataAndPhoneOfAnotherContact) {
    EXPECT_THROW(manager.update(anna, Contact("", "", "100000", "")), std::invalid_argument);
    EXPECT_THROW(manager.update(anna, Contact("Anna", "", "300000", "")), std::invalid_argument);
    EXPECT_EQ(manager.findById(anna)->getLastName(), "Smirnova");  // данные не изменились
}

TEST_F(ContactManagerTest, Search) {
    EXPECT_EQ(manager.search("work").size(), 2u);
    EXPECT_EQ(manager.search("PETROV").size(), 1u);
    EXPECT_EQ(manager.search("ya.ru").size(), 1u);
    EXPECT_EQ(manager.search("").size(), 3u);
    EXPECT_TRUE(manager.search("zzz").empty());
}

TEST_F(ContactManagerTest, SortByLastName) {
    manager.sortBy(SortField::LastName);
    EXPECT_EQ(manager.getAll()[0].getLastName(), "Abramov");
    EXPECT_EQ(manager.getAll()[1].getLastName(), "Petrov");
    EXPECT_EQ(manager.getAll()[2].getLastName(), "Smirnova");
}

TEST_F(ContactManagerTest, SortByFirstNameDescending) {
    manager.sortBy(SortField::FirstName, false);
    EXPECT_EQ(manager.getAll()[0].getFirstName(), "Ivan");
    EXPECT_EQ(manager.getAll()[2].getFirstName(), "Anna");
}

TEST_F(ContactManagerTest, SortByPhoneAndBackById) {
    manager.sortBy(SortField::Phone);
    EXPECT_EQ(manager.getAll()[0].getPhone(), "100000");
    manager.sortBy(SortField::Id);
    EXPECT_EQ(manager.getAll()[0].getId(), 1);
    EXPECT_EQ(manager.getAll()[2].getId(), 3);
}

TEST_F(ContactManagerTest, ClearResetsIds) {
    manager.clear();
    EXPECT_TRUE(manager.empty());
    EXPECT_EQ(manager.add(Contact("A", "", "12345", "")), 1);
}

// ---------------------------------------------------------------------------
// FileStorage — каждый тест работает со своим временным файлом
// ---------------------------------------------------------------------------

class FileStorageTest : public ::testing::Test {
protected:
    void TearDown() override { std::remove(path); }

    const char* path = "test_contacts.txt";
    FileStorage storage{path};
};

TEST_F(FileStorageTest, SaveAndLoadRoundTrip) {
    ContactManager m;
    m.add(Contact("Ivan", "Petrov", "+79001112233", "ivan@mail.ru", "work"));
    m.add(Contact("Анна", "Смирнова", "89005556677", ""));
    storage.save(m);

    ContactManager loaded;
    int skipped = -1;
    ASSERT_TRUE(storage.load(loaded, &skipped));
    EXPECT_EQ(skipped, 0);
    ASSERT_EQ(loaded.size(), 2u);
    EXPECT_EQ(loaded.findById(1)->getEmail(), "ivan@mail.ru");
    EXPECT_EQ(loaded.findById(2)->getFirstName(), "Анна");  // кириллица сохраняется
}

TEST_F(FileStorageTest, IdsArePreservedAndContinue) {
    ContactManager m;
    m.add(Contact("A", "", "11111", ""));
    m.add(Contact("B", "", "22222", ""));
    m.remove(1);
    storage.save(m);

    ContactManager loaded;
    storage.load(loaded);
    EXPECT_TRUE(loaded.findById(2).has_value());
    EXPECT_FALSE(loaded.findById(1).has_value());
    EXPECT_EQ(loaded.add(Contact("C", "", "33333", "")), 3);
}

TEST_F(FileStorageTest, SpecialCharactersAreEscaped) {
    ContactManager m;
    m.add(Contact("A", "B", "12345", "", "a;b\\c\nd"));
    storage.save(m);

    ContactManager loaded;
    storage.load(loaded);
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded.getAll()[0].getNote(), "a;b\\c\nd");
}

TEST_F(FileStorageTest, CorruptedLinesAreSkipped) {
    {
        std::ofstream out(path);
        out << "id;firstName;lastName;phone;email;note\n"
            << "1;Ivan;Petrov;12345;;\n"
            << "abc;Bad;Id;12345;;\n"       // id не число
            << "2;Too;Few;Fields\n"         // мало полей
            << "1;Dup;Id;54321;;\n"         // повторяющийся id
            << "3;Anna;Smirnova;67890;;\n";
    }
    ContactManager loaded;
    int skipped = 0;
    ASSERT_TRUE(storage.load(loaded, &skipped));
    EXPECT_EQ(loaded.size(), 2u);
    EXPECT_EQ(skipped, 3);
}

TEST_F(FileStorageTest, MissingFileReturnsFalseAndKeepsData) {
    ContactManager m;
    m.add(Contact("A", "", "12345", ""));
    FileStorage missing("no_such_file_123.txt");
    EXPECT_FALSE(missing.load(m));
    EXPECT_EQ(m.size(), 1u);
}

// ---------------------------------------------------------------------------
// TextUtils — регистр русских букв
// ---------------------------------------------------------------------------

TEST(TextUtilsTest, ToLowerLatinAndCyrillic) {
    EXPECT_EQ(Text::toLower("Ivan PETROV"), "ivan petrov");
    EXPECT_EQ(Text::toLower("АБВГДЕЁЖЗИЙКЛМНОП"), "абвгдеёжзийклмноп");
    EXPECT_EQ(Text::toLower("РСТУФХЦЧШЩЪЫЬЭЮЯ"), "рстуфхцчшщъыьэюя");
    EXPECT_EQ(Text::toLower("уже маленькие"), "уже маленькие");
    EXPECT_EQ(Text::toLower("+7 (900) 1"), "+7 (900) 1");
}

TEST(TextUtilsTest, ContainsAndEqualsIgnoreCase) {
    EXPECT_TRUE(Text::containsIgnoreCase("Смирнова Анна", "СМИР"));
    EXPECT_TRUE(Text::containsIgnoreCase("Смирнова Анна", "анна"));
    EXPECT_FALSE(Text::containsIgnoreCase("Смирнова Анна", "петр"));
    EXPECT_TRUE(Text::equalsIgnoreCase("Работа", "РАБОТА"));
    EXPECT_FALSE(Text::equalsIgnoreCase("Работа", "Работ"));
}

TEST(ContactTest, MatchesCyrillicAndGroup) {
    Contact c("Анна", "Смирнова", "89005556677", "", "", "Семья");
    EXPECT_TRUE(c.matches("смирнова"));
    EXPECT_TRUE(c.matches("АННА"));
    EXPECT_TRUE(c.matches("семья"));
    EXPECT_FALSE(c.matches("работа"));
}

// ---------------------------------------------------------------------------
// Группы, сортировка без учёта регистра, восстановление контакта
// ---------------------------------------------------------------------------

class GroupsTest : public ::testing::Test {
protected:
    void SetUp() override {
        manager.add(Contact("Ivan", "Petrov", "300000", "", "", "Работа"));
        manager.add(Contact("anna", "smirnova", "100000", "", "", "Семья"));
        manager.add(Contact("Boris", "Abramov", "200000", "", "", "работа"));
        manager.add(Contact("Petr", "Sidorov", "400000", ""));  // без группы
    }

    ContactManager manager;
};

TEST_F(GroupsTest, FilterByGroupIgnoresCase) {
    EXPECT_EQ(manager.filterByGroup("РАБОТА").size(), 2u);
    EXPECT_EQ(manager.filterByGroup("семья").size(), 1u);
    EXPECT_TRUE(manager.filterByGroup("друзья").empty());
}

TEST_F(GroupsTest, GroupsAreUniqueAndSkipEmpty) {
    std::set<std::string> groups = manager.groups();
    EXPECT_EQ(groups.size(), 3u);  // "Работа" и "работа" записаны по-разному
    EXPECT_EQ(groups.count(""), 0u);
    EXPECT_EQ(groups.count("Семья"), 1u);
}

TEST_F(GroupsTest, SortIsCaseInsensitive) {
    manager.sortBy(SortField::FirstName);
    EXPECT_EQ(manager.getAll()[0].getFirstName(), "anna");  // маленькая буква не уходит в конец
    EXPECT_EQ(manager.getAll()[1].getFirstName(), "Boris");
}

TEST_F(GroupsTest, SortByGroup) {
    manager.sortBy(SortField::Group);
    EXPECT_EQ(manager.getAll()[0].getGroup(), "");  // пустая группа — первой
    EXPECT_EQ(manager.getAll()[3].getGroup(), "Семья");
}

TEST_F(GroupsTest, IndexOfAndRestore) {
    ASSERT_TRUE(manager.indexOf(2).has_value());
    EXPECT_EQ(*manager.indexOf(2), 1u);
    EXPECT_FALSE(manager.indexOf(99).has_value());

    Contact anna = *manager.findById(2);
    manager.remove(2);
    manager.restore(anna, 1);
    EXPECT_EQ(manager.getAll()[1].getId(), 2);
    EXPECT_EQ(manager.add(Contact("New", "", "555555", "")), 5);  // id не повторяются
}

// ---------------------------------------------------------------------------
// Паттерн «Команда» и отмена действий
// ---------------------------------------------------------------------------

class CommandTest : public ::testing::Test {
protected:
    void SetUp() override {
        manager.add(Contact("Ivan", "Petrov", "300000", "ivan@mail.ru"));
        manager.add(Contact("Anna", "Smirnova", "100000", ""));
        manager.add(Contact("Boris", "Abramov", "200000", ""));
    }

    ContactManager manager;
    CommandHistory history;
};

TEST_F(CommandTest, UndoAdd) {
    auto command = std::make_unique<AddCommand>(Contact("Petr", "Sidorov", "400000", ""));
    AddCommand* add = command.get();
    history.execute(std::move(command), manager);
    EXPECT_EQ(add->getId(), 4);
    EXPECT_EQ(manager.size(), 4u);

    EXPECT_EQ(history.undo(manager), "добавление контакта «Sidorov Petr»");
    EXPECT_EQ(manager.size(), 3u);
    EXPECT_FALSE(manager.findById(4).has_value());
}

TEST_F(CommandTest, UndoRemoveRestoresIdAndPosition) {
    history.execute(std::make_unique<RemoveCommand>(2), manager);
    EXPECT_FALSE(manager.findById(2).has_value());

    history.undo(manager);
    ASSERT_EQ(manager.size(), 3u);
    EXPECT_EQ(manager.getAll()[1].getId(), 2);
    EXPECT_EQ(manager.getAll()[1].getLastName(), "Smirnova");
}

TEST_F(CommandTest, UndoUpdateRestoresOldData) {
    history.execute(std::make_unique<UpdateCommand>(1, Contact("Ivan", "Ivanov", "300000", "")), manager);
    EXPECT_EQ(manager.findById(1)->getLastName(), "Ivanov");

    history.undo(manager);
    EXPECT_EQ(manager.findById(1)->getLastName(), "Petrov");
    EXPECT_EQ(manager.findById(1)->getEmail(), "ivan@mail.ru");
}

TEST_F(CommandTest, FailedCommandIsNotStored) {
    EXPECT_THROW(history.execute(std::make_unique<RemoveCommand>(99), manager), std::invalid_argument);
    EXPECT_THROW(history.execute(std::make_unique<AddCommand>(Contact("X", "", "100000", "")), manager),
                 std::invalid_argument);  // повторяющийся телефон
    EXPECT_THROW(history.execute(std::make_unique<UpdateCommand>(1, Contact("", "", "1", "")), manager),
                 std::invalid_argument);
    EXPECT_FALSE(history.canUndo());
    EXPECT_EQ(manager.size(), 3u);
}

TEST_F(CommandTest, UndoInReverseOrder) {
    history.execute(std::make_unique<RemoveCommand>(1), manager);
    history.execute(std::make_unique<AddCommand>(Contact("Petr", "", "400000", "")), manager);
    history.execute(std::make_unique<UpdateCommand>(2, Contact("Anna", "Ivanova", "100000", "")), manager);
    EXPECT_EQ(history.size(), 3u);

    EXPECT_EQ(history.undo(manager), "изменение контакта «Smirnova Anna»");
    EXPECT_EQ(history.undo(manager), "добавление контакта «Petr»");
    EXPECT_EQ(history.undo(manager), "удаление контакта «Petrov Ivan»");
    EXPECT_FALSE(history.canUndo());
    EXPECT_THROW(history.undo(manager), std::logic_error);

    ASSERT_EQ(manager.size(), 3u);
    EXPECT_EQ(manager.getAll()[0].getLastName(), "Petrov");
    EXPECT_EQ(manager.getAll()[1].getLastName(), "Smirnova");
}

TEST(CommandHistoryTest, KeepsOnlyLastCommands) {
    ContactManager manager;
    CommandHistory history(2);
    history.execute(std::make_unique<AddCommand>(Contact("A", "", "11111", "")), manager);
    history.execute(std::make_unique<AddCommand>(Contact("B", "", "22222", "")), manager);
    history.execute(std::make_unique<AddCommand>(Contact("C", "", "33333", "")), manager);
    EXPECT_EQ(history.size(), 2u);

    history.undo(manager);
    history.undo(manager);
    EXPECT_FALSE(history.canUndo());
    EXPECT_EQ(manager.size(), 1u);  // первое добавление уже не отменить
}

// ---------------------------------------------------------------------------
// CsvStorage, совместимость форматов, фабрика и полиморфизм хранилищ
// ---------------------------------------------------------------------------

class CsvStorageTest : public ::testing::Test {
protected:
    void TearDown() override { std::remove(path); }

    std::string readFile() const {
        std::ifstream in(path);
        std::stringstream buffer;
        buffer << in.rdbuf();
        return buffer.str();
    }

    const char* path = "test_contacts.csv";
    CsvStorage storage{path};
};

TEST_F(CsvStorageTest, SaveAndLoadRoundTrip) {
    ContactManager m;
    m.add(Contact("Ivan", "Petrov", "+7 900 111-22-33", "ivan@mail.ru", "коллега, отдел \"ИТ\"", "Работа"));
    m.add(Contact("Анна", "Смирнова", "89005556677", "", "строка 1\nстрока 2", "Семья"));
    storage.save(m);

    ContactManager loaded;
    int skipped = -1;
    ASSERT_TRUE(storage.load(loaded, &skipped));
    EXPECT_EQ(skipped, 0);
    ASSERT_EQ(loaded.size(), 2u);
    EXPECT_EQ(loaded.findById(1)->getNote(), "коллега, отдел \"ИТ\"");
    EXPECT_EQ(loaded.findById(1)->getGroup(), "Работа");
    EXPECT_EQ(loaded.findById(2)->getFirstName(), "Анна");
    EXPECT_EQ(loaded.findById(2)->getNote(), "строка 1\nстрока 2");
}

TEST_F(CsvStorageTest, FileHasBomHeaderAndQuotes) {
    ContactManager m;
    m.add(Contact("Ivan", "Petrov", "12345", "", "a,b", ""));
    storage.save(m);

    std::string text = readFile();
    EXPECT_EQ(text.rfind("\xEF\xBB\xBFid,firstName,lastName,phone,email,note,group\n", 0), 0u);
    EXPECT_NE(text.find("1,Ivan,Petrov,12345,,\"a,b\","), std::string::npos);
}

TEST_F(CsvStorageTest, ReadsFileWrittenByHandAndSkipsBadRecords) {
    {
        std::ofstream out(path);
        out << "id,firstName,lastName,phone,email,note,group\n"
            << "1,Ivan,Petrov,12345,,\"note with \"\"quotes\"\"\",Работа\n"
            << "x,Bad,Id,12345,,,\n"     // id не число
            << "2,Too,Few\n"             // мало полей
            << "3,Anna,Smirnova,67890,,,\n"
            << "4,Old,Format,55555,,note";  // 6 полей, без перевода строки в конце
    }
    ContactManager loaded;
    int skipped = 0;
    ASSERT_TRUE(storage.load(loaded, &skipped));
    EXPECT_EQ(loaded.size(), 3u);
    EXPECT_EQ(skipped, 2);
    EXPECT_EQ(loaded.findById(1)->getNote(), "note with \"quotes\"");
    EXPECT_EQ(loaded.findById(4)->getGroup(), "");
}

TEST_F(CsvStorageTest, MissingFileReturnsFalse) {
    CsvStorage missing("no_such_file_123.csv");
    ContactManager m;
    EXPECT_FALSE(missing.load(m));
}

TEST_F(FileStorageTest, GroupIsSavedAndOldFormatIsRead) {
    ContactManager m;
    m.add(Contact("Ivan", "Petrov", "12345", "", "", "Работа"));
    storage.save(m);
    ContactManager loaded;
    storage.load(loaded);
    EXPECT_EQ(loaded.findById(1)->getGroup(), "Работа");

    {
        std::ofstream out(path);
        out << "id;firstName;lastName;phone;email;note\n"  // файл первой версии программы
            << "1;Ivan;Petrov;12345;;work\n";
    }
    int skipped = -1;
    ASSERT_TRUE(storage.load(loaded, &skipped));
    EXPECT_EQ(skipped, 0);
    EXPECT_EQ(loaded.findById(1)->getNote(), "work");
    EXPECT_EQ(loaded.findById(1)->getGroup(), "");
}

TEST(StorageFactoryTest, ChoosesClassByExtension) {
    std::unique_ptr<Storage> csv = createStorage("contacts.csv");
    std::unique_ptr<Storage> csvUpper = createStorage("CONTACTS.CSV");
    std::unique_ptr<Storage> txt = createStorage("contacts.txt");
    std::unique_ptr<Storage> other = createStorage("contacts");

    EXPECT_NE(dynamic_cast<CsvStorage*>(csv.get()), nullptr);
    EXPECT_NE(dynamic_cast<CsvStorage*>(csvUpper.get()), nullptr);
    EXPECT_NE(dynamic_cast<FileStorage*>(txt.get()), nullptr);
    EXPECT_NE(dynamic_cast<FileStorage*>(other.get()), nullptr);
    EXPECT_EQ(csv->formatName(), "CSV");
    EXPECT_EQ(csv->getPath(), "contacts.csv");
}

TEST(StoragePolymorphismTest, AllStoragesWorkThroughBaseClass) {
    ContactManager original;
    original.add(Contact("Ivan", "Petrov", "12345", "ivan@mail.ru", "a;b,c", "Работа"));
    original.add(Contact("Анна", "Смирнова", "67890", ""));

    std::vector<std::unique_ptr<Storage>> storages;
    storages.push_back(createStorage("poly_test.txt"));
    storages.push_back(createStorage("poly_test.csv"));

    for (const std::unique_ptr<Storage>& storage : storages) {
        storage->save(original);  // вызывается save нужного наследника
        ContactManager loaded;
        ASSERT_TRUE(storage->load(loaded)) << storage->formatName();
        ASSERT_EQ(loaded.size(), 2u) << storage->formatName();
        EXPECT_EQ(loaded.findById(1)->getNote(), "a;b,c") << storage->formatName();
        EXPECT_EQ(loaded.findById(2)->getLastName(), "Смирнова") << storage->formatName();
        std::remove(storage->getPath().c_str());
    }
}
