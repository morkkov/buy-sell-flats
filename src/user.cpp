#include "user.h"
#include "exceptions.h"
#include <iostream>

namespace agency {

void Administrator::printMenu() const {
    std::cout << "\n--- Меню администратора ---\n"
              << "1. Просмотр пользователей\n"
              << "2. Добавить пользователя\n"
              << "3. Изменить пользователя\n"
              << "4. Удалить пользователя\n"
              << "5. Просмотр квартир\n"
              << "0. Выход\n";
}

void Realtor::printMenu() const {
    std::cout << "\n--- Меню риелтора ---\n"
              << "1. Просмотр квартир\n"
              << "2. Добавить квартиру\n"
              << "3. Поиск и фильтрация\n"
              << "4. Сортировка по цене\n"
              << "5. Обработать заявку\n"
              << "6. Оформить сделку\n"
              << "7. Изменить квартиру\n"
              << "8. Удалить квартиру\n"
              << "9. Просмотр заявок\n"
              << "10. Просмотр сделок\n"
              << "0. Выход\n";
}

void ClientUser::printMenu() const {
    std::cout << "\n--- Меню клиента ---\n"
              << "1. Просмотр свободных квартир\n"
              << "2. Поиск квартир\n"
              << "3. Оставить заявку\n"
              << "4. Мои заявки\n"
              << "0. Выход\n";
}

std::shared_ptr<User> UserFactory::create(int id, const std::string& login,
                                          const std::string& encryptedPassword,
                                          const std::string& role,
                                          const std::string& fullName,
                                          const std::string& phone) {
    if (role == "admin") {
        return std::make_shared<Administrator>(id, login, encryptedPassword, fullName, phone);
    }
    if (role == "realtor") {
        return std::make_shared<Realtor>(id, login, encryptedPassword, fullName, phone);
    }
    if (role == "client") {
        return std::make_shared<ClientUser>(id, login, encryptedPassword, fullName, phone);
    }
    throw AuthException("Неизвестная роль пользователя");
}

} // namespace agency
