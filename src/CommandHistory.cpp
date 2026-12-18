#include "CommandHistory.h"

#include <stdexcept>
#include <utility>

void CommandHistory::execute(std::unique_ptr<Command> command, ContactManager& manager) {
    command->execute(manager);  // если здесь будет исключение, до push_back дело не дойдёт
    done_.push_back(std::move(command));
    if (done_.size() > limit_) done_.pop_front();  // самые старые действия забываются
}

std::string CommandHistory::undo(ContactManager& manager) {
    if (done_.empty()) throw std::logic_error("Нечего отменять");

    std::unique_ptr<Command> last = std::move(done_.back());
    done_.pop_back();
    last->undo(manager);
    return last->description();
}
