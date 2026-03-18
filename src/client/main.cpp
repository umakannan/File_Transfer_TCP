#include <iostream>
#include <string>
#include <cstring>
#include "network.h"
#include "protocol.h"
#include "file_handler.h"
#include "checksum.h"

// Define the directory where files to send are located
const std::string SEND_FILES_DIR = "send_files/";

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cout << "Usage: " << argv[0] << " <server_ip> <port> <filepath>" << std::endl;
        return 1;
    }
    
    std::string serverIp = argv[1];
    int port = std::atoi(argv[2]);
    std::string filepath = argv[3];
    
    if (port <= 0 || port > 65535) {
        std::cerr << "Invalid port number" << std::endl;
        return 1;
    }
    
    FileHandler fileHandler;
    if (!fileHandler.openForRead(SEND_FILES_DIR + filepath)) {
        std::cerr << fileHandler.getError() << std::endl;
        return 1;
    }
    
    uint64_t fileSize = fileHandler.getFileSize();
    std::string filename = fileHandler.getFileName();
    
    std::cout << "Calculating checksum..." << std::endl;
    std::string checksum = Checksum::calculateFileSHA256(SEND_FILES_DIR + filepath);
    if (checksum.empty()) {
        std::cerr << "Failed to calculate checksum" << std::endl;
        return 1;
    }
    std::cout << "Checksum: " << checksum << std::endl;
    
    Network network;
    if (!network.initialize()) {
        std::cerr << "Failed to initialize network" << std::endl;
        return 1;
    }
    
    socket_t sock = network.createSocket();
    if (sock == INVALID_SOCKET_VALUE) {
        std::cerr << "Failed to create socket: " << network.getLastError() << std::endl;
        return 1;
    }
    
    std::cout << "Connecting to " << serverIp << ":" << port << "..." << std::endl;
    if (!network.connectToServer(sock, serverIp, port)) {
        std::cerr << "Failed to connect: " << network.getLastError() << std::endl;
        network.closeSocket(sock);
        return 1;
    }
    std::cout << "Connected successfully" << std::endl;
    
    if (!Protocol::sendHandshake(sock)) {
        std::cerr << "Failed to send handshake" << std::endl;
        network.closeSocket(sock);
        return 1;
    }
    
    if (!Protocol::receiveHandshake(sock)) {
        std::cerr << "Failed to receive handshake response" << std::endl;
        network.closeSocket(sock);
        return 1;
    }
    std::cout << "Handshake successful" << std::endl;
    
    FileMetadata metadata;
    metadata.filename = filename;
    metadata.filesize = fileSize;
    metadata.checksum = checksum;
    metadata.chunkSize = Protocol::DEFAULT_CHUNK_SIZE;
    
    if (!Protocol::sendMetadata(sock, metadata)) {
        std::cerr << "Failed to send metadata" << std::endl;
        network.closeSocket(sock);
        return 1;
    }
    std::cout << "Metadata sent" << std::endl;
    
    std::cout << "Transferring file: " << filename << " (" << fileSize << " bytes)" << std::endl;
    
    uint64_t totalChunks = (fileSize + metadata.chunkSize - 1) / metadata.chunkSize;
    uint64_t chunkId = 0;
    uint64_t sentBytes = 0;
    
    while (!fileHandler.isEOF()) {
        std::vector<uint8_t> chunkData;
        if (!fileHandler.readChunk(chunkData, metadata.chunkSize)) {
            break;
        }
        
        if (!Protocol::sendChunk(sock, chunkId, chunkData)) {
            std::cerr << "Failed to send chunk " << chunkId << std::endl;
            network.closeSocket(sock);
            fileHandler.close();
            return 1;
        }
        
        uint64_t ackChunkId;
        if (!Protocol::receiveAck(sock, ackChunkId)) {
            std::cerr << "Failed to receive ACK for chunk " << chunkId << std::endl;
            network.closeSocket(sock);
            fileHandler.close();
            return 1;
        }
        
        if (ackChunkId != chunkId) {
            std::cerr << "ACK mismatch. Expected " << chunkId << ", got " << ackChunkId << std::endl;
            network.closeSocket(sock);
            fileHandler.close();
            return 1;
        }
        
        sentBytes += chunkData.size();
        chunkId++;
        
        if (chunkId % 100 == 0 || chunkId == totalChunks) {
            float progress = (float)sentBytes / fileSize * 100.0f;
            std::cout << "Progress: " << progress << "%" << std::endl;
        }
    }
    
    fileHandler.close();
    
    if (!Protocol::receiveComplete(sock)) {
        std::cerr << "Failed to receive completion signal" << std::endl;
        network.closeSocket(sock);
        return 1;
    }
    
    std::cout << "File transfer completed successfully!" << std::endl;
    
    network.closeSocket(sock);
    return 0;
}
