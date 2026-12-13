#pragma once
#include "entity.h"
#include "exceptions.h"
#include <iostream>
#include <sstream>
#include <string>

namespace agency {

enum class ApartmentStatus { Free, Booked, Sold };
enum class RequestStatus { New, Approved, Rejected, Done };

inline std::string toString(ApartmentStatus status) {
    switch (status) {
        case ApartmentStatus::Free: return "free";
        case ApartmentStatus::Booked: return "booked";
        case ApartmentStatus::Sold: return "sold";
    }
    return "free";
}

inline ApartmentStatus apartmentStatusFrom(const std::string& text) {
    if (text == "booked") return ApartmentStatus::Booked;
    if (text == "sold") return ApartmentStatus::Sold;
    return ApartmentStatus::Free;
}

inline std::string toString(RequestStatus status) {
    switch (status) {
        case RequestStatus::New: return "new";
        case RequestStatus::Approved: return "approved";
        case RequestStatus::Rejected: return "rejected";
        case RequestStatus::Done: return "done";
    }
    return "new";
}

inline RequestStatus requestStatusFrom(const std::string& text) {
    if (text == "approved") return RequestStatus::Approved;
    if (text == "rejected") return RequestStatus::Rejected;
    if (text == "done") return RequestStatus::Done;
    return RequestStatus::New;
}

class Apartment : public Entity {
public:
    Apartment() = default;
    Apartment(int id, std::string address, std::string district, int rooms,
              double area, double price, ApartmentStatus status, int realtorId)
        : Entity(id), address_(std::move(address)), district_(std::move(district)),
          rooms_(rooms), area_(area), price_(price), status_(status), realtorId_(realtorId) {}

    std::string typeName() const override { return "Apartment"; }

    const std::string& address() const { return address_; }
    const std::string& district() const { return district_; }
    int rooms() const { return rooms_; }
    double area() const { return area_; }
    double price() const { return price_; }
    ApartmentStatus status() const { return status_; }
    int realtorId() const { return realtorId_; }

    void setAddress(const std::string& value) { address_ = value; }
    void setDistrict(const std::string& value) { district_ = value; }
    void setRooms(int value) { rooms_ = value; }
    void setArea(double value) { area_ = value; }
    void setPrice(double value) { price_ = value; }
    void setRealtorId(int value) { realtorId_ = value; }

    bool matches(const std::string& district) const { return district_ == district; }
    bool matches(int rooms) const { return rooms_ == rooms; }
    bool matches(double minPrice, double maxPrice) const {
        return price_ >= minPrice && price_ <= maxPrice;
    }

    void changeStatus(ApartmentStatus next) {
        const bool ok =
            (status_ == ApartmentStatus::Free && next == ApartmentStatus::Booked) ||
            (status_ == ApartmentStatus::Booked && next == ApartmentStatus::Sold) ||
            (status_ == ApartmentStatus::Booked && next == ApartmentStatus::Free) ||
            (status_ == ApartmentStatus::Free && next == ApartmentStatus::Sold);
        if (!ok) {
            throw StatusException("Недопустимый переход статуса квартиры");
        }
        status_ = next;
    }

    friend std::ostream& operator<<(std::ostream& os, const Apartment& item);
    friend std::istream& operator>>(std::istream& is, Apartment& item);

private:
    std::string address_;
    std::string district_;
    int rooms_ = 0;
    double area_ = 0;
    double price_ = 0;
    ApartmentStatus status_ = ApartmentStatus::Free;
    int realtorId_ = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Apartment& item) {
    os << item.id_ << ';' << item.address_ << ';' << item.district_ << ';'
       << item.rooms_ << ';' << item.area_ << ';' << item.price_ << ';'
       << toString(item.status_) << ';' << item.realtorId_;
    return os;
}

inline std::istream& operator>>(std::istream& is, Apartment& item) {
    std::string line;
    if (!std::getline(is, line)) {
        return is;
    }
    std::stringstream ss(line);
    std::string id, rooms, area, price, status, realtor;
    std::getline(ss, id, ';');
    std::getline(ss, item.address_, ';');
    std::getline(ss, item.district_, ';');
    std::getline(ss, rooms, ';');
    std::getline(ss, area, ';');
    std::getline(ss, price, ';');
    std::getline(ss, status, ';');
    std::getline(ss, realtor, ';');
    item.id_ = std::stoi(id);
    item.rooms_ = std::stoi(rooms);
    item.area_ = std::stod(area);
    item.price_ = std::stod(price);
    item.status_ = apartmentStatusFrom(status);
    item.realtorId_ = std::stoi(realtor);
    return is;
}

class Request : public Entity {
public:
    Request() = default;
    Request(int id, int clientId, int apartmentId, std::string createdAt,
            RequestStatus status, std::string comment)
        : Entity(id), clientId_(clientId), apartmentId_(apartmentId),
          createdAt_(std::move(createdAt)), status_(status), comment_(std::move(comment)) {}

    std::string typeName() const override { return "Request"; }
    int clientId() const { return clientId_; }
    int apartmentId() const { return apartmentId_; }
    const std::string& createdAt() const { return createdAt_; }
    RequestStatus status() const { return status_; }
    const std::string& comment() const { return comment_; }
    void setStatus(RequestStatus status) { status_ = status; }

    friend std::ostream& operator<<(std::ostream& os, const Request& item);
    friend std::istream& operator>>(std::istream& is, Request& item);

private:
    int clientId_ = 0;
    int apartmentId_ = 0;
    std::string createdAt_;
    RequestStatus status_ = RequestStatus::New;
    std::string comment_;
};

inline std::ostream& operator<<(std::ostream& os, const Request& item) {
    os << item.id_ << ';' << item.clientId_ << ';' << item.apartmentId_ << ';'
       << item.createdAt_ << ';' << toString(item.status_) << ';' << item.comment_;
    return os;
}

class Deal : public Entity {
public:
    Deal() = default;
    Deal(int id, int requestId, int apartmentId, int clientId, int realtorId,
         double price, std::string date)
        : Entity(id), requestId_(requestId), apartmentId_(apartmentId),
          clientId_(clientId), realtorId_(realtorId), price_(price), date_(std::move(date)) {}

    std::string typeName() const override { return "Deal"; }
    int requestId() const { return requestId_; }
    int apartmentId() const { return apartmentId_; }
    int clientId() const { return clientId_; }
    int realtorId() const { return realtorId_; }
    double price() const { return price_; }
    const std::string& date() const { return date_; }

    friend std::ostream& operator<<(std::ostream& os, const Deal& item);
    friend std::istream& operator>>(std::istream& is, Deal& item);

private:
    int requestId_ = 0;
    int apartmentId_ = 0;
    int clientId_ = 0;
    int realtorId_ = 0;
    double price_ = 0;
    std::string date_;
};

inline std::ostream& operator<<(std::ostream& os, const Deal& item) {
    os << item.id_ << ';' << item.requestId_ << ';' << item.apartmentId_ << ';'
       << item.clientId_ << ';' << item.realtorId_ << ';' << item.price_ << ';' << item.date_;
    return os;
}

class Report : public Entity {
public:
    Report() = default;
    Report(int id, int dealId, std::string fileName, std::string createdAt)
        : Entity(id), dealId_(dealId), fileName_(std::move(fileName)), createdAt_(std::move(createdAt)) {}

    std::string typeName() const override { return "Report"; }
    int dealId() const { return dealId_; }
    const std::string& fileName() const { return fileName_; }
    const std::string& createdAt() const { return createdAt_; }

    friend std::ostream& operator<<(std::ostream& os, const Report& item);
    friend std::istream& operator>>(std::istream& is, Report& item);

private:
    int dealId_ = 0;
    std::string fileName_;
    std::string createdAt_;
};

inline std::ostream& operator<<(std::ostream& os, const Report& item) {
    os << item.id_ << ';' << item.dealId_ << ';' << item.fileName_ << ';' << item.createdAt_;
    return os;
}


inline std::istream& operator>>(std::istream& is, Request& item) {
    std::string line;
    if (!std::getline(is, line)) return is;
    std::stringstream ss(line);
    std::string id, client, apartment, created, status;
    std::getline(ss, id, ';');
    std::getline(ss, client, ';');
    std::getline(ss, apartment, ';');
    std::getline(ss, created, ';');
    std::getline(ss, status, ';');
    std::getline(ss, item.comment_, ';');
    item.id_ = std::stoi(id);
    item.clientId_ = std::stoi(client);
    item.apartmentId_ = std::stoi(apartment);
    item.createdAt_ = created;
    item.status_ = requestStatusFrom(status);
    return is;
}

inline std::istream& operator>>(std::istream& is, Deal& item) {
    std::string line;
    if (!std::getline(is, line)) return is;
    std::stringstream ss(line);
    std::string id, request, apartment, client, realtor, price, date;
    std::getline(ss, id, ';');
    std::getline(ss, request, ';');
    std::getline(ss, apartment, ';');
    std::getline(ss, client, ';');
    std::getline(ss, realtor, ';');
    std::getline(ss, price, ';');
    std::getline(ss, date, ';');
    item.id_ = std::stoi(id);
    item.requestId_ = std::stoi(request);
    item.apartmentId_ = std::stoi(apartment);
    item.clientId_ = std::stoi(client);
    item.realtorId_ = std::stoi(realtor);
    item.price_ = std::stod(price);
    item.date_ = date;
    return is;
}

inline std::istream& operator>>(std::istream& is, Report& item) {
    std::string line;
    if (!std::getline(is, line)) return is;
    std::stringstream ss(line);
    std::string id, deal, name, created;
    std::getline(ss, id, ';');
    std::getline(ss, deal, ';');
    std::getline(ss, name, ';');
    std::getline(ss, created, ';');
    item.id_ = std::stoi(id);
    item.dealId_ = std::stoi(deal);
    item.fileName_ = name;
    item.createdAt_ = created;
    return is;
}

} // namespace agency
