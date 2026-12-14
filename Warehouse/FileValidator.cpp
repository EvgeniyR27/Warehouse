#include "FileValidator.h"

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {
    std::string trimLineEnding(std::string line) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        return line;
    }
} // namespace

std::string FileValidator::computeCRC32(const std::string& data) {
    uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char byte : data) {
        crc ^= static_cast<uint32_t>(byte);
        for (int bit = 0; bit < 8; ++bit) {
            if (crc & 1u) {
                crc = (crc >> 1) ^ 0xEDB88320u;
            }
            else {
                crc >>= 1;
            }
        }
    }
    crc ^= 0xFFFFFFFFu;

    std::ostringstream oss;
    oss << std::uppercase << std::hex << std::setfill('0') << std::setw(8) << crc;
    return oss.str();
}

bool FileValidator::validateSignature(std::istream& is) {
    std::string signatureLine;
    if (!std::getline(is, signatureLine)) {
        return false;
    }
    return trimLineEnding(std::move(signatureLine)) == kExpectedSignature;
}

bool FileValidator::validateVersion(std::istream& is) {
    std::string versionLine;
    if (!std::getline(is, versionLine)) {
        return false;
    }
    versionLine = trimLineEnding(std::move(versionLine));
    if (versionLine.empty()) {
        return false;
    }

    try {
        size_t processed = 0;
        int version = std::stoi(versionLine, &processed);
        return processed == versionLine.size() && version == kExpectedVersion;
    }
    catch (...) {
        return false;
    }
}

bool FileValidator::validateChecksum(std::istream& is) {
    std::string checksumLine;
    if (!std::getline(is, checksumLine)) {
        return false;
    }
    std::string expectedChecksum = trimLineEnding(std::move(checksumLine));
    if (expectedChecksum.size() != 8) {
        return false;
    }

    std::ostringstream payloadBuffer;
    payloadBuffer << is.rdbuf();
    std::string payload = payloadBuffer.str();

    if (payload.empty()) {
        return false;
    }

    return computeCRC32(payload) == expectedChecksum;
}

bool FileValidator::validate(const std::string& filename) {
    if (filename.empty()) {
        return false;
    }

    // RAII: std::ifstream автоматически закрывается при выходе из области видимости
    std::ifstream file(filename, std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    return validateSignature(file) &&
        validateVersion(file) &&
        validateChecksum(file);
}