#pragma once
#include <stdexcept>
#include <string>

namespace agency {

class AppException : public std::runtime_error {
public:
    explicit AppException(const std::string& message) : std::runtime_error(message) {}
};

class AuthException : public AppException {
public:
    explicit AuthException(const std::string& message) : AppException(message) {}
};

class StatusException : public AppException {
public:
    explicit StatusException(const std::string& message) : AppException(message) {}
};

class FileException : public AppException {
public:
    explicit FileException(const std::string& message) : AppException(message) {}
};

} // namespace agency
