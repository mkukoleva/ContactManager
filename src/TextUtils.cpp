#include "TextUtils.h"

#include <cctype>

namespace Text {

// В UTF-8 русская буква занимает 2 байта. Стандартная std::tolower работает
// с одним байтом, поэтому русские буквы переводятся отдельно:
//   А..П = D0 90..D0 9F  ->  а..п = D0 B0..D0 BF   (второй байт + 0x20)
//   Р..Я = D0 A0..D0 AF  ->  р..я = D1 80..D1 8F   (первый байт D1, второй - 0x20)
//   Ё    = D0 81         ->  ё    = D1 91
std::string toLower(const std::string& s) {
    std::string result;
    result.reserve(s.size());

    for (std::size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);

        if (c < 0x80) {  // обычный символ ASCII
            result += static_cast<char>(std::tolower(c));
            continue;
        }

        if (c == 0xD0 && i + 1 < s.size()) {
            unsigned char next = static_cast<unsigned char>(s[i + 1]);
            if (next >= 0x90 && next <= 0x9F) {
                result += static_cast<char>(0xD0);
                result += static_cast<char>(next + 0x20);
                ++i;
                continue;
            }
            if (next >= 0xA0 && next <= 0xAF) {
                result += static_cast<char>(0xD1);
                result += static_cast<char>(next - 0x20);
                ++i;
                continue;
            }
            if (next == 0x81) {
                result += static_cast<char>(0xD1);
                result += static_cast<char>(0x91);
                ++i;
                continue;
            }
        }

        result += static_cast<char>(c);  // остальные байты копируются как есть
    }
    return result;
}

bool containsIgnoreCase(const std::string& text, const std::string& query) {
    return toLower(text).find(toLower(query)) != std::string::npos;
}

bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    return toLower(a) == toLower(b);
}

}
