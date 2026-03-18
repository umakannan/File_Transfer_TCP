#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <string>
#include <cstdint>
#include <vector>

class Checksum {
public:
    static std::string calculateFileSHA256(const std::string& filepath);
    static std::string calculateBufferSHA256(const std::vector<uint8_t>& data);
    static std::string calculateBufferSHA256(const uint8_t* data, size_t length);

private:
    static std::string toHexString(const uint8_t* data, size_t length);
};

#endif
