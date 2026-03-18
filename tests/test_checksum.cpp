#include <iostream>
#include <fstream>
#include <cassert>
#include <vector>
#include "../include/checksum.h"

void testBufferChecksum() {
    std::vector<uint8_t> data = {'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd'};
    std::string checksum = Checksum::calculateBufferSHA256(data);
    
    std::string expected = "a591a6d40bf420404a011733cfb7b190d62c65bf0bcda32b57b277d9ad9f146e";
    
    assert(!checksum.empty());
    assert(checksum == expected);
    
    std::cout << "Buffer checksum test passed" << std::endl;
}

void testFileChecksum() {
    const char* testFile = "test_checksum_file.txt";
    
    std::ofstream file(testFile, std::ios::binary);
    file << "Hello World";
    file.close();
    
    std::string checksum = Checksum::calculateFileSHA256(testFile);
    std::string expected = "a591a6d40bf420404a011733cfb7b190d62c65bf0bcda32b57b277d9ad9f146e";
    
    assert(!checksum.empty());
    assert(checksum == expected);
    
    remove(testFile);
    
    std::cout << "File checksum test passed" << std::endl;
}

void testEmptyBuffer() {
    std::vector<uint8_t> data;
    std::string checksum = Checksum::calculateBufferSHA256(data);
    
    std::string expected = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
    
    assert(!checksum.empty());
    assert(checksum == expected);
    
    std::cout << "Empty buffer checksum test passed" << std::endl;
}

void testLargeBuffer() {
    std::vector<uint8_t> data(1024 * 1024);
    for (size_t i = 0; i < data.size(); ++i) {
        data[i] = i % 256;
    }
    
    std::string checksum = Checksum::calculateBufferSHA256(data);
    assert(!checksum.empty());
    assert(checksum.length() == 64);
    
    std::cout << "Large buffer checksum test passed" << std::endl;
}

int main() {
    std::cout << "Running checksum tests..." << std::endl;
    
    testBufferChecksum();
    testFileChecksum();
    testEmptyBuffer();
    testLargeBuffer();
    
    std::cout << "All checksum tests passed!" << std::endl;
    return 0;
}
