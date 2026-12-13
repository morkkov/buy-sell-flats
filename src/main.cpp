#include "cipher.h"
#include "domain.h"
#include "exceptions.h"
#include "repository.h"
#include "session.h"
#include "user.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace agency;

namespace {

std::string today() {
    const std::time_t now = std::time(nullptr);
    char buf[16] = {};
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", std::localtime(&now));
    return buf;
}

std::vector<std::string> split(const std::string& line, char sep) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, sep)) {
        parts.push_back(item);
    }
    return parts;
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw FileException("Конец ввода");
    }
    return line;
}

int readInt(const std::string& prompt) {
    while (true) {
        const std::string line = readLine(prompt);
        try {
            std::size_t pos = 0;
            const int value = std::stoi(line, &pos);
            if (pos == line.size()) {
                return value;
            }
        } catch (...) {
        }
        std::cout << "Ошибка: введите целое число.\n";
    }
}

double readDouble(const std::string& prompt) {
    while (true) {
        const std::string line = readLine(prompt);
        try {
            std::size_t pos = 0;
            const double value = std::stod(line, &pos);
            if (pos == line.size()) {
                return value;
            }
        } catch (...) {
        }
        std::cout << "Ошибка: введите число.\n";
    }
}

std::string ruApartment(ApartmentStatus status) {
    switch (status) {
        case ApartmentStatus::Free: return "свободна";
        case ApartmentStatus::Booked: return "забронирована";
        case ApartmentStatus::Sold: return "продана";
    }
    return "свободна";
}

std::string ruRequest(RequestStatus status) {
    switch (status) {
        case RequestStatus::New: return "новая";
        case RequestStatus::Approved: return "одобрена";
        case RequestStatus::Rejected: return "отклонена";
        case RequestStatus::Done: return "завершена";
    }
    return "новая";
}

std::string ruRole(const std::string& role) {
    if (role == "admin") return "администратор";
    if (role == "realtor") return "риелтор";
    if (role == "client") return "клиент";
    return role;
}

std::vector<std::shared_ptr<User>> loadUsers(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw FileException("Не удалось открыть users.txt");
    }
    std::vector<std::shared_ptr<User>> users;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto p = split(line, ';');
        if (p.size() < 6) continue;
        users.push_back(UserFactory::create(std::stoi(p[0]), p[1], p[2], p[3], p[4], p[5]));
    }
    return users;
}

void saveUsers(const std::string& path, const std::vector<std::shared_ptr<User>>& users) {
    std::ofstream out(path);
    if (!out) throw FileException("Не удалось сохранить users.txt");
    for (const auto& user : users) {
        out << *user << '\n';
    }
}

std::shared_ptr<User> authorize(const std::vector<std::shared_ptr<User>>& users,
                                const std::string& login,
                                const std::string& password) {
    for (const auto& user : users) {
        if (user->login() == login) {
            if (!user->checkPassword(password)) {
                throw AuthException("Неверный пароль");
            }
            Session::instance().setUser(user);
            return user;
        }
    }
    throw AuthException("Пользователь не найден");
}

void printApartments(const std::vector<Apartment>& items, bool onlyFree) {
    bool any = false;
    for (const auto& item : items) {
        if (onlyFree && item.status() != ApartmentStatus::Free) continue;
        std::cout << item.id() << ". " << item.address() << ", " << item.district()
                  << ", комнат: " << item.rooms() << ", " << item.area() << " м2, "
                  << item.price() << " руб., статус: " << ruApartment(item.status()) << '\n';
        any = true;
    }
    if (!any) {
        std::cout << "Записи не найдены.\n";
    }
}

void printUsers(const std::vector<std::shared_ptr<User>>& users) {
    for (const auto& user : users) {
        std::cout << user->id() << ". " << user->login() << ", "
                  << ruRole(user->roleName()) << ", " << user->fullName()
                  << ", " << user->phone() << '\n';
    }
}

void printRequests(const std::vector<Request>& items, int onlyClientId = 0) {
    bool any = false;
    for (const auto& item : items) {
        if (onlyClientId != 0 && item.clientId() != onlyClientId) continue;
        std::cout << item.id() << ". клиент " << item.clientId()
                  << ", квартира " << item.apartmentId()
                  << ", " << item.createdAt()
                  << ", статус: " << ruRequest(item.status())
                  << ", комментарий: " << item.comment() << '\n';
        any = true;
    }
    if (!any) {
        std::cout << "Заявки не найдены.\n";
    }
}

void printDeals(const std::vector<Deal>& items) {
    if (items.empty()) {
        std::cout << "Сделки отсутствуют.\n";
        return;
    }
    for (const auto& item : items) {
        std::cout << item.id() << ". заявка " << item.requestId()
                  << ", квартира " << item.apartmentId()
                  << ", клиент " << item.clientId()
                  << ", риелтор " << item.realtorId()
                  << ", " << item.price() << " руб., " << item.date() << '\n';
    }
}

std::shared_ptr<User> findUser(const std::vector<std::shared_ptr<User>>& users, int id) {
    for (const auto& user : users) {
        if (user->id() == id) return user;
    }
    return nullptr;
}

bool loginTaken(const std::vector<std::shared_ptr<User>>& users, const std::string& login) {
    for (const auto& user : users) {
        if (user->login() == login) return true;
    }
    return false;
}

void addUser(std::vector<std::shared_ptr<User>>& users) {
    const std::string login = readLine("Логин: ");
    if (login.empty()) throw StatusException("Логин не может быть пустым");
    if (loginTaken(users, login)) throw StatusException("Такой логин уже существует");
    const std::string password = readLine("Пароль: ");
    if (password.empty()) throw StatusException("Пароль не может быть пустым");
    const std::string role = readLine("Роль (admin/realtor/client): ");
    const std::string fullName = readLine("ФИО: ");
    const std::string phone = readLine("Телефон: ");
    auto user = UserFactory::create(Entity::takeNextId(), login, Cipher::encrypt(password),
                                    role, fullName, phone);
    users.push_back(user);
    std::cout << "Пользователь добавлен, код " << user->id() << ".\n";
}

void editUser(std::vector<std::shared_ptr<User>>& users) {
    printUsers(users);
    const int id = readInt("Код пользователя: ");
    auto user = findUser(users, id);
    if (!user) throw StatusException("Пользователь не найден");
    const std::string fullName = readLine("Новое ФИО (пусто – без изменений): ");
    const std::string phone = readLine("Новый телефон (пусто – без изменений): ");
    const std::string password = readLine("Новый пароль (пусто – без изменений): ");
    if (!fullName.empty()) user->setFullName(fullName);
    if (!phone.empty()) user->setPhone(phone);
    if (!password.empty()) user->setPassword(password);
    std::cout << "Данные пользователя обновлены.\n";
}

void deleteUser(std::vector<std::shared_ptr<User>>& users, int currentId) {
    printUsers(users);
    const int id = readInt("Код пользователя для удаления: ");
    if (id == currentId) throw StatusException("Нельзя удалить текущего пользователя");
    auto it = std::find_if(users.begin(), users.end(),
                           [id](const std::shared_ptr<User>& user) { return user->id() == id; });
    if (it == users.end()) throw StatusException("Пользователь не найден");
    if ((*it)->role() == Role::Admin) {
        int admins = 0;
        for (const auto& user : users) {
            if (user->role() == Role::Admin) ++admins;
        }
        if (admins <= 1) throw StatusException("Нельзя удалить последнего администратора");
    }
    users.erase(it);
    std::cout << "Пользователь удален.\n";
}

void addApartment(FileRepository<Apartment>& apartments, int realtorId) {
    const std::string address = readLine("Адрес: ");
    const std::string district = readLine("Район: ");
    const int rooms = readInt("Число комнат: ");
    const double area = readDouble("Площадь: ");
    const double price = readDouble("Цена: ");
    if (rooms <= 0 || area <= 0 || price <= 0) {
        throw StatusException("Число комнат, площадь и цена должны быть положительными");
    }
    Apartment item(Entity::takeNextId(), address, district, rooms, area, price,
                   ApartmentStatus::Free, realtorId);
    apartments.add(item);
    std::cout << "Квартира добавлена, код " << item.id() << ".\n";
}

void editApartment(FileRepository<Apartment>& apartments) {
    printApartments(apartments.items(), false);
    const int id = readInt("Код квартиры: ");
    Apartment* item = apartments.findById(id);
    if (!item) throw StatusException("Квартира не найдена");
    if (item->status() == ApartmentStatus::Sold) {
        throw StatusException("Проданную квартиру изменять нельзя");
    }
    const std::string address = readLine("Новый адрес (пусто – без изменений): ");
    const std::string district = readLine("Новый район (пусто – без изменений): ");
    const std::string roomsLine = readLine("Новое число комнат (пусто – без изменений): ");
    const std::string areaLine = readLine("Новая площадь (пусто – без изменений): ");
    const std::string priceLine = readLine("Новая цена (пусто – без изменений): ");
    if (!address.empty()) item->setAddress(address);
    if (!district.empty()) item->setDistrict(district);
    if (!roomsLine.empty()) item->setRooms(std::stoi(roomsLine));
    if (!areaLine.empty()) item->setArea(std::stod(areaLine));
    if (!priceLine.empty()) item->setPrice(std::stod(priceLine));
    std::cout << "Данные квартиры обновлены.\n";
}

void deleteApartment(FileRepository<Apartment>& apartments) {
    printApartments(apartments.items(), false);
    const int id = readInt("Код квартиры для удаления: ");
    Apartment* item = apartments.findById(id);
    if (!item) throw StatusException("Квартира не найдена");
    if (item->status() != ApartmentStatus::Free) {
        throw StatusException("Удалять можно только свободную квартиру");
    }
    apartments.removeById(id);
    std::cout << "Квартира удалена.\n";
}

void searchApartments(const std::vector<Apartment>& items, bool onlyFree) {
    const std::string district = readLine("Район (пусто – любой): ");
    const std::string roomsLine = readLine("Число комнат (пусто – любое): ");
    const std::string minLine = readLine("Минимальная цена (пусто – без ограничения): ");
    const std::string maxLine = readLine("Максимальная цена (пусто – без ограничения): ");
    int rooms = 0;
    double minPrice = 0;
    double maxPrice = 0;
    if (!roomsLine.empty()) rooms = std::stoi(roomsLine);
    if (!minLine.empty()) minPrice = std::stod(minLine);
    if (!maxLine.empty()) maxPrice = std::stod(maxLine);
    std::vector<Apartment> found;
    for (const auto& item : items) {
        if (onlyFree && item.status() != ApartmentStatus::Free) continue;
        if (!district.empty() && !item.matches(district)) continue;
        if (rooms > 0 && !item.matches(rooms)) continue;
        if (!minLine.empty() && !maxLine.empty() && !item.matches(minPrice, maxPrice)) continue;
        if (!minLine.empty() && maxLine.empty() && item.price() < minPrice) continue;
        if (minLine.empty() && !maxLine.empty() && item.price() > maxPrice) continue;
        found.push_back(item);
    }
    printApartments(found, false);
}

void processRequest(FileRepository<Apartment>& apartments, FileRepository<Request>& requests) {
    printRequests(requests.items());
    const int requestId = readInt("Код заявки: ");
    Request* request = requests.findById(requestId);
    if (!request) throw StatusException("Заявка не найдена");
    if (request->status() != RequestStatus::New) {
        throw StatusException("Обрабатывать можно только новую заявку");
    }
    std::cout << "1. Одобрить и забронировать\n2. Отклонить\n";
    const int action = readInt("Действие: ");
    Apartment* apartment = apartments.findById(request->apartmentId());
    if (!apartment) throw StatusException("Квартира не найдена");
    if (action == 1) {
        if (apartment->status() != ApartmentStatus::Free) {
            throw StatusException("Квартира недоступна для бронирования");
        }
        apartment->changeStatus(ApartmentStatus::Booked);
        request->setStatus(RequestStatus::Approved);
        std::cout << "Заявка одобрена, квартира забронирована.\n";
    } else if (action == 2) {
        request->setStatus(RequestStatus::Rejected);
        std::cout << "Заявка отклонена.\n";
    } else {
        throw StatusException("Неизвестное действие");
    }
}

void createDeal(FileRepository<Apartment>& apartments,
                FileRepository<Request>& requests,
                FileRepository<Deal>& deals,
                FileRepository<Report>& reports,
                int requestId,
                int realtorId) {
    Request* request = requests.findById(requestId);
    if (!request) throw StatusException("Заявка не найдена");
    if (request->status() != RequestStatus::Approved) {
        throw StatusException("Сделку можно оформить только по одобренной заявке");
    }
    Apartment* apartment = apartments.findById(request->apartmentId());
    if (!apartment) throw StatusException("Квартира не найдена");
    if (apartment->status() != ApartmentStatus::Booked) {
        throw StatusException("Квартира недоступна для продажи");
    }
    apartment->changeStatus(ApartmentStatus::Sold);
    request->setStatus(RequestStatus::Done);
    Deal deal(Entity::takeNextId(), request->id(), apartment->id(),
              request->clientId(), realtorId, apartment->price(), today());
    deals.add(deal);
    std::filesystem::create_directories("reports");
    const std::string fileName = "reports/deal_" + std::to_string(deal.id()) + ".txt";
    std::ofstream reportFile(fileName);
    if (!reportFile) throw FileException("Не удалось создать файл отчета");
    reportFile << "Отчет по сделке " << deal.id() << '\n'
               << "Квартира: " << apartment->address() << '\n'
               << "Район: " << apartment->district() << '\n'
               << "Цена: " << deal.price() << '\n'
               << "Клиент: " << request->clientId() << '\n'
               << "Риелтор: " << realtorId << '\n'
               << "Дата: " << deal.date() << '\n';
    reports.add(Report(Entity::takeNextId(), deal.id(), fileName, today()));
    std::cout << "Сделка оформлена, отчет сохранен в " << fileName << ".\n";
}

void leaveRequest(FileRepository<Apartment>& apartments,
                  FileRepository<Request>& requests,
                  int clientId) {
    printApartments(apartments.items(), true);
    const int apartmentId = readInt("Код квартиры: ");
    Apartment* apartment = apartments.findById(apartmentId);
    if (!apartment) throw StatusException("Квартира не найдена");
    if (apartment->status() != ApartmentStatus::Free) {
        throw StatusException("Заявку можно оставить только на свободную квартиру");
    }
    for (const auto& item : requests.items()) {
        if (item.clientId() == clientId && item.apartmentId() == apartmentId &&
            (item.status() == RequestStatus::New || item.status() == RequestStatus::Approved)) {
            throw StatusException("По этой квартире уже есть активная заявка");
        }
    }
    const std::string comment = readLine("Комментарий: ");
    Request request(Entity::takeNextId(), clientId, apartmentId, today(),
                    RequestStatus::New, comment);
    requests.add(request);
    std::cout << "Заявка создана, код " << request.id() << ".\n";
}

void handleAdmin(std::shared_ptr<User> user,
                 std::vector<std::shared_ptr<User>>& users,
                 FileRepository<Apartment>& apartments,
                 int choice) {
    if (choice == 1) printUsers(users);
    else if (choice == 2) addUser(users);
    else if (choice == 3) editUser(users);
    else if (choice == 4) deleteUser(users, user->id());
    else if (choice == 5) printApartments(apartments.items(), false);
    else std::cout << "Неизвестный пункт меню.\n";
}

void handleRealtor(std::shared_ptr<User> user,
                   FileRepository<Apartment>& apartments,
                   FileRepository<Request>& requests,
                   FileRepository<Deal>& deals,
                   FileRepository<Report>& reports,
                   int choice) {
    if (choice == 1) {
        printApartments(apartments.items(), false);
    } else if (choice == 2) {
        addApartment(apartments, user->id());
    } else if (choice == 3) {
        searchApartments(apartments.items(), false);
    } else if (choice == 4) {
        std::sort(apartments.items().begin(), apartments.items().end(),
                  [](const Apartment& a, const Apartment& b) { return a.price() < b.price(); });
        apartments.rebuildIndex();
        printApartments(apartments.items(), false);
    } else if (choice == 5) {
        processRequest(apartments, requests);
    } else if (choice == 6) {
        printRequests(requests.items());
        const int requestId = readInt("Код заявки: ");
        createDeal(apartments, requests, deals, reports, requestId, user->id());
    } else if (choice == 7) {
        editApartment(apartments);
    } else if (choice == 8) {
        deleteApartment(apartments);
    } else if (choice == 9) {
        printRequests(requests.items());
    } else if (choice == 10) {
        printDeals(deals.items());
    } else {
        std::cout << "Неизвестный пункт меню.\n";
    }
}

void handleClient(std::shared_ptr<User> user,
                  FileRepository<Apartment>& apartments,
                  FileRepository<Request>& requests,
                  int choice) {
    if (choice == 1) printApartments(apartments.items(), true);
    else if (choice == 2) searchApartments(apartments.items(), true);
    else if (choice == 3) leaveRequest(apartments, requests, user->id());
    else if (choice == 4) printRequests(requests.items(), user->id());
    else std::cout << "Неизвестный пункт меню.\n";
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    try {
        auto users = loadUsers("data/users.txt");
        FileRepository<Apartment> apartments;
        FileRepository<Request> requests;
        FileRepository<Deal> deals;
        FileRepository<Report> reports;
        apartments.load("data/apartments.txt");
        requests.load("data/requests.txt");
        deals.load("data/deals.txt");
        reports.load("data/reports.txt");

        std::shared_ptr<User> user;
        while (!user) {
            const std::string login = readLine("Логин: ");
            if (login.empty()) {
                std::cout << "Выход без авторизации.\n";
                return 0;
            }
            const std::string password = readLine("Пароль: ");
            try {
                user = authorize(users, login, password);
            } catch (const AuthException& ex) {
                std::cout << "Ошибка: " << ex.what() << '\n';
            }
        }
        std::cout << "Добро пожаловать, " << user->fullName() << " (" << ruRole(user->roleName()) << ")\n";

        int choice = -1;
        while (choice != 0) {
            user->printMenu();
            choice = readInt("Пункт: ");
            try {
                if (choice == 0) {
                    break;
                }
                if (user->role() == Role::Admin) {
                    handleAdmin(user, users, apartments, choice);
                } else if (user->role() == Role::Realtor) {
                    handleRealtor(user, apartments, requests, deals, reports, choice);
                } else {
                    handleClient(user, apartments, requests, choice);
                }
            } catch (const AppException& ex) {
                std::cout << "Ошибка: " << ex.what() << '\n';
            } catch (const std::exception& ex) {
                std::cout << "Ошибка: " << ex.what() << '\n';
            }
        }

        saveUsers("data/users.txt", users);
        apartments.save("data/apartments.txt");
        requests.save("data/requests.txt");
        deals.save("data/deals.txt");
        reports.save("data/reports.txt");
        std::cout << "Данные сохранены.\n";
    } catch (const AppException& ex) {
        std::cerr << "Ошибка: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
