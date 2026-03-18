#include <iostream>
#include <string>
#include <cstring>
#include "network.h"
#include "protocol.h"
#include "file_handler.h"
#include "checksum.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>

void handleClient(socket_t clientSock, const std::string& clientAddr) {
    std::cout << "Client connected from " << clientAddr << std::endl;
    
    if (!Protocol::receiveHandshake(clientSock)) {
        std::cerr << "Handshake failed" << std::endl;
        return;
    }
    std::cout << "Handshake successful" << std::endl;
    
    if (!Protocol::sendHandshake(clientSock)) {
        std::cerr << "Failed to send handshake response" << std::endl;
        return;
    }
    
    FileMetadata metadata;
    if (!Protocol::receiveMetadata(clientSock, metadata)) {
        std::cerr << "Failed to receive metadata" << std::endl;
        return;
    }
    
    std::cout << "Receiving file: " << metadata.filename << std::endl;
    std::cout << "Size: " << metadata.filesize << " bytes" << std::endl;
    std::cout << "Expected checksum: " << metadata.checksum << std::endl;
    
    FileHandler fileHandler;

    // Remove the directory path logic and revert to saving files in the current directory
    if (!fileHandler.openForWrite(metadata.filename)) {
        Protocol::sendError(clientSock, ErrorCode::DISK_FULL, "Cannot write file");
        std::cerr << fileHandler.getError() << std::endl;
        return;
    }
    
    uint64_t totalChunks = (metadata.filesize + metadata.chunkSize - 1) / metadata.chunkSize;
    uint64_t receivedBytes = 0;
    
    for (uint64_t chunkId = 0; chunkId < totalChunks; ++chunkId) {
        uint64_t recvChunkId;
        std::vector<uint8_t> chunkData;
        
        if (!Protocol::receiveChunk(clientSock, recvChunkId, chunkData)) {
            std::cerr << "Failed to receive chunk " << chunkId << std::endl;
            Protocol::sendError(clientSock, ErrorCode::TRANSFER_FAILED, "Chunk receive failed");
            fileHandler.close();
            return;
        }
        
        if (recvChunkId != chunkId) {
            std::cerr << "Chunk ID mismatch. Expected " << chunkId << ", got " << recvChunkId << std::endl;
            Protocol::sendError(clientSock, ErrorCode::TRANSFER_FAILED, "Chunk ID mismatch");
            fileHandler.close();
            return;
        }
        
        if (!fileHandler.writeChunk(chunkData)) {
            std::cerr << fileHandler.getError() << std::endl;
            Protocol::sendError(clientSock, ErrorCode::DISK_FULL, "Write failed");
            fileHandler.close();
            return;
        }
        
        if (!Protocol::sendAck(clientSock, chunkId)) {
            std::cerr << "Failed to send ACK for chunk " << chunkId << std::endl;
            fileHandler.close();
            return;
        }
        
        receivedBytes += chunkData.size();
        
        if ((chunkId + 1) % 100 == 0 || chunkId == totalChunks - 1) {
            float progress = (float)receivedBytes / metadata.filesize * 100.0f;
            std::cout << "Progress: " << progress << "%" << std::endl;
        }
    }
    
    fileHandler.close();
    
    // Remove checksum calculation with directory path
    std::string actualChecksum = Checksum::calculateFileSHA256(metadata.filename);
    std::cout << "Actual checksum: " << actualChecksum << std::endl;
    
    if (actualChecksum != metadata.checksum) {
        std::cerr << "Checksum mismatch! File may be corrupted." << std::endl;
        Protocol::sendError(clientSock, ErrorCode::CHECKSUM_MISMATCH, "Checksum verification failed");
        return;
    }
    
    std::cout << "Checksum verified successfully!" << std::endl;
    
    if (!Protocol::sendComplete(clientSock)) {
        std::cerr << "Failed to send completion signal" << std::endl;
        return;
    }
    
    std::cout << "File transfer completed successfully: " << metadata.filename << std::endl;
}

void ensureDirectoryExists(const std::string& dir) {
    struct stat st;
    if (stat(dir.c_str(), &st) != 0) {
        if (errno == ENOENT) {
            mkdir(dir.c_str(), 0777);
        }
    }
}

int main(int argc, char* argv[]) {
    int port = 8080;
    
    if (argc > 1) {
        port = std::atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            std::cerr << "Invalid port number" << std::endl;
            return 1;
        }
    }
    
    Network network;
    if (!network.initialize()) {
        std::cerr << "Failed to initialize network" << std::endl;
        return 1;
    }
    
    socket_t serverSock = network.createSocket();
    if (serverSock == INVALID_SOCKET_VALUE) {
        std::cerr << "Failed to create socket: " << network.getLastError() << std::endl;
        return 1;
    }
    
    if (!network.bindSocket(serverSock, port)) {
        std::cerr << "Failed to bind to port " << port << ": " << network.getLastError() << std::endl;
        network.closeSocket(serverSock);
        return 1;
    }
    
    if (!network.listenSocket(serverSock)) {
        std::cerr << "Failed to listen on socket: " << network.getLastError() << std::endl;
        network.closeSocket(serverSock);
        return 1;
    }
    
    std::cout << "Server listening on port " << port << std::endl;

    while (true) {
        std::string clientAddr;
        socket_t clientSock = network.acceptConnection(serverSock, clientAddr);
        
        if (clientSock == INVALID_SOCKET_VALUE) {
            std::cerr << "Failed to accept connection: " << network.getLastError() << std::endl;
            continue;
        }
        
        handleClient(clientSock, clientAddr);
        network.closeSocket(clientSock);
    }
    
    network.closeSocket(serverSock);
    return 0;
}
