#include <iostream>
#include <cassert>
#include <vector>
#include <cstring>
#include "../include/protocol.h"

void testMetadataSerialization() {
    FileMetadata original;
    original.filename = "testfile.dat";
    original.filesize = 1234567890;
    original.checksum = "abc123def456";
    original.chunkSize = 65536;
    
    std::vector<uint8_t> payload;
    
    uint32_t filenameLen = htonl(static_cast<uint32_t>(original.filename.size()));
    payload.insert(payload.end(), (uint8_t*)&filenameLen, (uint8_t*)&filenameLen + sizeof(filenameLen));
    payload.insert(payload.end(), original.filename.begin(), original.filename.end());
    
    uint64_t filesize = original.filesize;
    for (int i = 7; i >= 0; --i) {
        payload.push_back((filesize >> (i * 8)) & 0xFF);
    }
    
    uint32_t checksumLen = htonl(static_cast<uint32_t>(original.checksum.size()));
    payload.insert(payload.end(), (uint8_t*)&checksumLen, (uint8_t*)&checksumLen + sizeof(checksumLen));
    payload.insert(payload.end(), original.checksum.begin(), original.checksum.end());
    
    uint32_t chunkSize = htonl(original.chunkSize);
    payload.insert(payload.end(), (uint8_t*)&chunkSize, (uint8_t*)&chunkSize + sizeof(chunkSize));
    
    size_t offset = 0;
    FileMetadata decoded;
    
    uint32_t decodedFilenameLen;
    memcpy(&decodedFilenameLen, payload.data() + offset, sizeof(decodedFilenameLen));
    decodedFilenameLen = ntohl(decodedFilenameLen);
    offset += sizeof(decodedFilenameLen);
    
    decoded.filename = std::string(payload.begin() + offset, payload.begin() + offset + decodedFilenameLen);
    offset += decodedFilenameLen;
    
    decoded.filesize = 0;
    for (int i = 0; i < 8; ++i) {
        decoded.filesize = (decoded.filesize << 8) | payload[offset + i];
    }
    offset += 8;
    
    uint32_t decodedChecksumLen;
    memcpy(&decodedChecksumLen, payload.data() + offset, sizeof(decodedChecksumLen));
    decodedChecksumLen = ntohl(decodedChecksumLen);
    offset += sizeof(decodedChecksumLen);
    
    decoded.checksum = std::string(payload.begin() + offset, payload.begin() + offset + decodedChecksumLen);
    offset += decodedChecksumLen;
    
    uint32_t decodedChunkSize;
    memcpy(&decodedChunkSize, payload.data() + offset, sizeof(decodedChunkSize));
    decoded.chunkSize = ntohl(decodedChunkSize);
    
    assert(decoded.filename == original.filename);
    assert(decoded.filesize == original.filesize);
    assert(decoded.checksum == original.checksum);
    assert(decoded.chunkSize == original.chunkSize);
    
    std::cout << "Metadata serialization test passed" << std::endl;
}

void testChunkSerialization() {
    uint64_t originalChunkId = 42;
    std::vector<uint8_t> originalData = {1, 2, 3, 4, 5};
    
    std::vector<uint8_t> payload;
    for (int i = 7; i >= 0; --i) {
        payload.push_back((originalChunkId >> (i * 8)) & 0xFF);
    }
    payload.insert(payload.end(), originalData.begin(), originalData.end());
    
    uint64_t decodedChunkId = 0;
    for (int i = 0; i < 8; ++i) {
        decodedChunkId = (decodedChunkId << 8) | payload[i];
    }
    
    std::vector<uint8_t> decodedData(payload.begin() + 8, payload.end());
    
    assert(decodedChunkId == originalChunkId);
    assert(decodedData == originalData);
    
    std::cout << "Chunk serialization test passed" << std::endl;
}

void testAckSerialization() {
    uint64_t originalChunkId = 999;
    
    std::vector<uint8_t> payload;
    for (int i = 7; i >= 0; --i) {
        payload.push_back((originalChunkId >> (i * 8)) & 0xFF);
    }
    
    uint64_t decodedChunkId = 0;
    for (int i = 0; i < 8; ++i) {
        decodedChunkId = (decodedChunkId << 8) | payload[i];
    }
    
    assert(decodedChunkId == originalChunkId);
    
    std::cout << "ACK serialization test passed" << std::endl;
}

void testMessageTypes() {
    assert(static_cast<uint8_t>(MessageType::HANDSHAKE) == 0x01);
    assert(static_cast<uint8_t>(MessageType::METADATA) == 0x02);
    assert(static_cast<uint8_t>(MessageType::DATA_CHUNK) == 0x03);
    assert(static_cast<uint8_t>(MessageType::ACK) == 0x04);
    assert(static_cast<uint8_t>(MessageType::ERROR) == 0x05);
    assert(static_cast<uint8_t>(MessageType::COMPLETE) == 0x06);
    
    std::cout << "Message types test passed" << std::endl;
}

void testErrorCodes() {
    assert(static_cast<uint8_t>(ErrorCode::NONE) == 0x00);
    assert(static_cast<uint8_t>(ErrorCode::INVALID_REQUEST) == 0x01);
    assert(static_cast<uint8_t>(ErrorCode::FILE_NOT_FOUND) == 0x02);
    assert(static_cast<uint8_t>(ErrorCode::CHECKSUM_MISMATCH) == 0x03);
    assert(static_cast<uint8_t>(ErrorCode::TRANSFER_FAILED) == 0x04);
    assert(static_cast<uint8_t>(ErrorCode::DISK_FULL) == 0x05);
    
    std::cout << "Error codes test passed" << std::endl;
}

int main() {
    std::cout << "Running protocol tests..." << std::endl;
    
    testMetadataSerialization();
    testChunkSerialization();
    testAckSerialization();
    testMessageTypes();
    testErrorCodes();
    
    std::cout << "All protocol tests passed!" << std::endl;
    return 0;
}
