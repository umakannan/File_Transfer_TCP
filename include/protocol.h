#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>
#include <string>
#include <vector>
#include "network.h"

enum class MessageType : uint8_t {
    HANDSHAKE = 0x01,
    METADATA = 0x02,
    DATA_CHUNK = 0x03,
    ACK = 0x04,
    ERROR = 0x05,
    COMPLETE = 0x06
};

enum class ErrorCode : uint8_t {
    NONE = 0x00,
    INVALID_REQUEST = 0x01,
    FILE_NOT_FOUND = 0x02,
    CHECKSUM_MISMATCH = 0x03,
    TRANSFER_FAILED = 0x04,
    DISK_FULL = 0x05
};

struct FileMetadata {
    std::string filename;
    uint64_t filesize;
    std::string checksum;
    uint32_t chunkSize;
};

class Protocol {
public:
    static const uint32_t DEFAULT_CHUNK_SIZE = 1024 * 64; // 64 KB
    static const uint32_t MAX_FILENAME_LENGTH = 256;
    
    static bool sendHandshake(socket_t sock);
    static bool receiveHandshake(socket_t sock);
    
    static bool sendMetadata(socket_t sock, const FileMetadata& metadata);
    static bool receiveMetadata(socket_t sock, FileMetadata& metadata);
    
    static bool sendChunk(socket_t sock, uint64_t chunkId, const std::vector<uint8_t>& data);
    static bool receiveChunk(socket_t sock, uint64_t& chunkId, std::vector<uint8_t>& data);
    
    static bool sendAck(socket_t sock, uint64_t chunkId);
    static bool receiveAck(socket_t sock, uint64_t& chunkId);
    
    static bool sendError(socket_t sock, ErrorCode code, const std::string& message);
    static bool receiveError(socket_t sock, ErrorCode& code, std::string& message);
    
    static bool sendComplete(socket_t sock);
    static bool receiveComplete(socket_t sock);

private:
    static bool sendMessage(socket_t sock, MessageType type, const std::vector<uint8_t>& payload);
    static bool receiveMessage(socket_t sock, MessageType& type, std::vector<uint8_t>& payload);
    
    static bool sendAll(socket_t sock, const void* data, size_t length);
    static bool receiveAll(socket_t sock, void* buffer, size_t length);
};

#endif
