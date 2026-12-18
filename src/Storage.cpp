#include "Storage.h"

#include <stdexcept>

bool Storage::addRecord(const std::vector<std::string>& fields, ContactManager& target) {
    // 7 полей — текущий формат, 6 полей — старый формат без группы
    if (fields.size() != 6 && fields.size() != 7) return false;

    int id = 0;
    try {
        std::size_t pos = 0;
        id = std::stoi(fields[0], &pos);
        if (pos != fields[0].size()) return false;
    } catch (const std::exception&) {
        return false;
    }
    if (id <= 0 || target.findById(id)) return false;

    std::string group = fields.size() == 7 ? fields[6] : "";
    Contact c(fields[1], fields[2], fields[3], fields[4], fields[5], group);
    c.setId(id);
    target.addLoaded(c);
    return true;
}
