#include "checksum.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <openssl/sha.h>

std::string Checksum::calculateFileSHA256(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return "";
    }
    
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    
    const size_t bufferSize = 8192;
    char buffer[bufferSize];
    
    while (file.read(buffer, bufferSize) || file.gcount() > 0) {
        SHA256_Update(&sha256, buffer, file.gcount());
    }
    
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_Final(hash, &sha256);
    
    file.close();
    
    return toHexString(hash, SHA256_DIGEST_LENGTH);
}

std::string Checksum::calculateBufferSHA256(const std::vector<uint8_t>& data) {
    return calculateBufferSHA256(data.data(), data.size());
}

std::string Checksum::calculateBufferSHA256(const uint8_t* data, size_t length) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(data, length, hash);
    
    return toHexString(hash, SHA256_DIGEST_LENGTH);
}

std::string Checksum::toHexString(const uint8_t* data, size_t length) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    
    for (size_t i = 0; i < length; ++i) {
        ss << std::setw(2) << static_cast<int>(data[i]);
    }
    
    return ss.str();
}
