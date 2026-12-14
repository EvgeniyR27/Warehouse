#pragma once

#include <istream>
#include <string>

class FileValidator {
public:
    static constexpr const char* kExpectedSignature = "SHOP_SAVE_V1";
    static constexpr int kExpectedVersion = 1;

    static bool validate(const std::string& filename);
    static bool validateSignature(std::istream& is);
    static bool validateVersion(std::istream& is);
    static bool validateChecksum(std::istream& is);

    static std::string computeCRC32(const std::string& data);
};