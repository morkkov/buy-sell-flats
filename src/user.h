#pragma once
#include "entity.h"
#include "cipher.h"
#include "exceptions.h"
#include <iostream>
#include <memory>
#include <string>

namespace agency {

enum class Role { Admin, Realtor, Client };

class User : public Entity {
public:
    User(int id, std::string login, std::string encryptedPassword,
         std::string fullName, std::string phone)
        : Entity(id),
          login_(std::move(login)),
          encryptedPassword_(std::move(encryptedPassword)),
          fullName_(std::move(fullName)),
          phone_(std::move(phone)) {}

    virtual Role role() const = 0;
    virtual std::string roleName() const = 0;
    virtual void printMenu() const = 0;

    const std::string& login() const { return login_; }
    const std::string& fullName() const { return fullName_; }
    const std::string& phone() const { return phone_; }
    const std::string& encryptedPassword() const { return encryptedPassword_; }

    bool checkPassword(const std::string& plain) const {
        return encryptedPassword_ == Cipher::encrypt(plain);
    }

    void setPassword(const std::string& plain) {
        encryptedPassword_ = Cipher::encrypt(plain);
    }

    void setFullName(const std::string& value) { fullName_ = value; }
    void setPhone(const std::string& value) { phone_ = value; }

    friend std::ostream& operator<<(std::ostream& os, const User& user);

protected:
    std::string login_;
    std::string encryptedPassword_;
    std::string fullName_;
    std::string phone_;
};

inline std::ostream& operator<<(std::ostream& os, const User& user) {
    os << user.id_ << ';' << user.login_ << ';' << user.encryptedPassword_ << ';'
       << user.roleName() << ';' << user.fullName_ << ';' << user.phone_;
    return os;
}

class Administrator : public User {
public:
    using User::User;
    Role role() const override { return Role::Admin; }
    std::string roleName() const override { return "admin"; }
    std::string typeName() const override { return "Administrator"; }
    void printMenu() const override;
};

class Realtor : public User {
public:
    using User::User;
    Role role() const override { return Role::Realtor; }
    std::string roleName() const override { return "realtor"; }
    std::string typeName() const override { return "Realtor"; }
    void printMenu() const override;
};

class ClientUser : public User {
public:
    using User::User;
    Role role() const override { return Role::Client; }
    std::string roleName() const override { return "client"; }
    std::string typeName() const override { return "Client"; }
    void printMenu() const override;
};

class UserFactory {
public:
    static std::shared_ptr<User> create(int id, const std::string& login,
                                        const std::string& encryptedPassword,
                                        const std::string& role,
                                        const std::string& fullName,
                                        const std::string& phone);
};

} // namespace agency
