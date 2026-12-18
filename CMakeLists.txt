cmake_minimum_required(VERSION 3.20)
project(ContactManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# GoogleTest скачивается автоматически при первой загрузке проекта
include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Библиотека с логикой (без консольного интерфейса) — её используют и программа, и тесты
add_library(contacts_core
        src/TextUtils.cpp
        src/Contact.cpp
        src/Validator.cpp
        src/ContactManager.cpp
        src/Storage.cpp
        src/FileStorage.cpp
        src/CsvStorage.cpp
        src/StorageFactory.cpp
        src/Commands.cpp
        src/CommandHistory.cpp
)
target_include_directories(contacts_core PUBLIC include)

# Консольное приложение
add_executable(ContactManager src/main.cpp src/ConsoleUI.cpp)
target_link_libraries(ContactManager PRIVATE contacts_core)

# Тесты (GoogleTest)
enable_testing()
add_executable(tests tests/tests.cpp)
target_link_libraries(tests PRIVATE contacts_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(tests)
