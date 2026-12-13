#pragma once
#include "user.h"
#include <memory>

namespace agency {

class Session {
public:
    static Session& instance() {
        static Session session;
        return session;
    }

    void setUser(std::shared_ptr<User> user) { current_ = std::move(user); }
    std::shared_ptr<User> current() const { return current_; }
    bool isAuthorized() const { return static_cast<bool>(current_); }

    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

private:
    Session() = default;
    std::shared_ptr<User> current_;
};

} // namespace agency
