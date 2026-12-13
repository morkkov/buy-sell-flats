#pragma once
#include <string>
#include <sstream>
#include <iomanip>

namespace agency {

class Cipher {
public:
    static std::string encrypt(std::string plain);
    static std::string decrypt(const std::string& encoded);

private:
    static const char key_;
    static void xorInPlace(std::string& data);
};

inline const char Cipher::key_ = 0x5A;

inline void Cipher::xorInPlace(std::string& data) {
    for (char& ch : data) {
        ch = static_cast<char>(ch ^ key_);
    }
}

inline std::string Cipher::encrypt(std::string plain) {
    xorInPlace(plain);
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (unsigned char ch : plain) {
        out << std::setw(2) << static_cast<int>(ch);
    }
    return out.str();
}

inline std::string Cipher::decrypt(const std::string& encoded) {
    std::string raw;
    for (std::size_t i = 0; i + 1 < encoded.size(); i += 2) {
        raw.push_back(static_cast<char>(std::stoi(encoded.substr(i, 2), nullptr, 16)));
    }
    xorInPlace(raw);
    return raw;
}

} // namespace agency
