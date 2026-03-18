#include "protocol.h"
#include <cstring>
#include <arpa/inet.h>

bool Protocol::sendMessage(socket_t sock, MessageType type, const std::vector<uint8_t>& payload) {
    uint8_t msgType = static_cast<uint8_t>(type);
    uint32_t payloadSize = htonl(static_cast<uint32_t>(payload.size()));
    
    if (!sendAll(sock, &msgType, sizeof(msgType))) return false;
    if (!sendAll(sock, &payloadSize, sizeof(payloadSize))) return false;
    
    if (!payload.empty()) {
        if (!sendAll(sock, payload.data(), payload.size())) return false;
    }
    
    return true;
}

bool Protocol::receiveMessage(socket_t sock, MessageType& type, std::vector<uint8_t>& payload) {
    uint8_t msgType;
    uint32_t payloadSize;
    
    if (!receiveAll(sock, &msgType, sizeof(msgType))) return false;
    if (!receiveAll(sock, &payloadSize, sizeof(payloadSize))) return false;
    
    type = static_cast<MessageType>(msgType);
    payloadSize = ntohl(payloadSize);
    
    if (payloadSize > 0) {
        payload.resize(payloadSize);
        if (!receiveAll(sock, payload.data(), payloadSize)) return false;
    } else {
        payload.clear();
    }
    
    return true;
}

bool Protocol::sendAll(socket_t sock, const void* data, size_t length) {
    const char* ptr = static_cast<const char*>(data);
    size_t remaining = length;
    
    while (remaining > 0) {
        Network net;
        ssize_t sent = net.sendData(sock, ptr, remaining);
        if (sent <= 0) return false;
        
        ptr += sent;
        remaining -= sent;
    }
    
    return true;
}

bool Protocol::receiveAll(socket_t sock, void* buffer, size_t length) {
    char* ptr = static_cast<char*>(buffer);
    size_t remaining = length;
    
    while (remaining > 0) {
        Network net;
        ssize_t received = net.receiveData(sock, ptr, remaining);
        if (received <= 0) return false;
        
        ptr += received;
        remaining -= received;
    }
    
    return true;
}

bool Protocol::sendHandshake(socket_t sock) {
    std::vector<uint8_t> payload = {'F', 'T', 'P', '1'};
    return sendMessage(sock, MessageType::HANDSHAKE, payload);
}

bool Protocol::receiveHandshake(socket_t sock) {
    MessageType type;
    std::vector<uint8_t> payload;
    
    if (!receiveMessage(sock, type, payload)) return false;
    if (type != MessageType::HANDSHAKE) return false;
    if (payload.size() != 4) return false;
    
    return (payload[0] == 'F' && payload[1] == 'T' && 
            payload[2] == 'P' && payload[3] == '1');
}

bool Protocol::sendMetadata(socket_t sock, const FileMetadata& metadata) {
    std::vector<uint8_t> payload;
    
    uint32_t filenameLen = htonl(static_cast<uint32_t>(metadata.filename.size()));
    payload.insert(payload.end(), (uint8_t*)&filenameLen, (uint8_t*)&filenameLen + sizeof(filenameLen));
    payload.insert(payload.end(), metadata.filename.begin(), metadata.filename.end());
    
    uint64_t filesize = metadata.filesize;
    for (int i = 7; i >= 0; --i) {
        payload.push_back((filesize >> (i * 8)) & 0xFF);
    }
    
    uint32_t checksumLen = htonl(static_cast<uint32_t>(metadata.checksum.size()));
    payload.insert(payload.end(), (uint8_t*)&checksumLen, (uint8_t*)&checksumLen + sizeof(checksumLen));
    payload.insert(payload.end(), metadata.checksum.begin(), metadata.checksum.end());
    
    uint32_t chunkSize = htonl(metadata.chunkSize);
    payload.insert(payload.end(), (uint8_t*)&chunkSize, (uint8_t*)&chunkSize + sizeof(chunkSize));
    
    return sendMessage(sock, MessageType::METADATA, payload);
}

bool Protocol::receiveMetadata(socket_t sock, FileMetadata& metadata) {
    MessageType type;
    std::vector<uint8_t> payload;
    
    if (!receiveMessage(sock, type, payload)) return false;
    if (type != MessageType::METADATA) return false;
    
    size_t offset = 0;
    
    uint32_t filenameLen;
    memcpy(&filenameLen, payload.data() + offset, sizeof(filenameLen));
    filenameLen = ntohl(filenameLen);
    offset += sizeof(filenameLen);
    
    metadata.filename = std::string(payload.begin() + offset, payload.begin() + offset + filenameLen);
    offset += filenameLen;
    
    metadata.filesize = 0;
    for (int i = 0; i < 8; ++i) {
        metadata.filesize = (metadata.filesize << 8) | payload[offset + i];
    }
    offset += 8;
    
    uint32_t checksumLen;
    memcpy(&checksumLen, payload.data() + offset, sizeof(checksumLen));
    checksumLen = ntohl(checksumLen);
    offset += sizeof(checksumLen);
    
    metadata.checksum = std::string(payload.begin() + offset, payload.begin() + offset + checksumLen);
    offset += checksumLen;
    
    uint32_t chunkSize;
    memcpy(&chunkSize, payload.data() + offset, sizeof(chunkSize));
    metadata.chunkSize = ntohl(chunkSize);
    
    return true;
}

bool Protocol::sendChunk(socket_t sock, uint64_t chunkId, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> payload;
    
    for (int i = 7; i >= 0; --i) {
        payload.push_back((chunkId >> (i * 8)) & 0xFF);
    }
    
    payload.insert(payload.end(), data.begin(), data.end());
    
    return sendMessage(sock, MessageType::DATA_CHUNK, payload);
}

bool Protocol::receiveChunk(socket_t sock, uint64_t& chunkId, std::vector<uint8_t>& data) {
    MessageType type;
    std::vector<uint8_t> payload;
    
    if (!receiveMessage(sock, type, payload)) return false;
    if (type != MessageType::DATA_CHUNK) return false;
    if (payload.size() < 8) return false;
    
    chunkId = 0;
    for (int i = 0; i < 8; ++i) {
        chunkId = (chunkId << 8) | payload[i];
    }
    
    data.assign(payload.begin() + 8, payload.end());
    
    return true;
}

bool Protocol::sendAck(socket_t sock, uint64_t chunkId) {
    std::vector<uint8_t> payload;
    
    for (int i = 7; i >= 0; --i) {
        payload.push_back((chunkId >> (i * 8)) & 0xFF);
    }
    
    return sendMessage(sock, MessageType::ACK, payload);
}

bool Protocol::receiveAck(socket_t sock, uint64_t& chunkId) {
    MessageType type;
    std::vector<uint8_t> payload;
    
    if (!receiveMessage(sock, type, payload)) return false;
    if (type != MessageType::ACK) return false;
    if (payload.size() != 8) return false;
    
    chunkId = 0;
    for (int i = 0; i < 8; ++i) {
        chunkId = (chunkId << 8) | payload[i];
    }
    
    return true;
}

bool Protocol::sendError(socket_t sock, ErrorCode code, const std::string& message) {
    std::vector<uint8_t> payload;
    
    payload.push_back(static_cast<uint8_t>(code));
    payload.insert(payload.end(), message.begin(), message.end());
    
    return sendMessage(sock, MessageType::ERROR, payload);
}

bool Protocol::receiveError(socket_t sock, ErrorCode& code, std::string& message) {
    MessageType type;
    std::vector<uint8_t> payload;
    
    if (!receiveMessage(sock, type, payload)) return false;
    if (type != MessageType::ERROR) return false;
    if (payload.empty()) return false;
    
    code = static_cast<ErrorCode>(payload[0]);
    message = std::string(payload.begin() + 1, payload.end());
    
    return true;
}

bool Protocol::sendComplete(socket_t sock) {
    std::vector<uint8_t> payload;
    return sendMessage(sock, MessageType::COMPLETE, payload);
}

bool Protocol::receiveComplete(socket_t sock) {
    MessageType type;
    std::vector<uint8_t> payload;
    
    if (!receiveMessage(sock, type, payload)) return false;
    return type == MessageType::COMPLETE;
}
