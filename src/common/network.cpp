#include "network.h"
#include <cstring>
#include <errno.h>

Network::Network() : initialized(false) {}

Network::~Network() {
    cleanup();
}

bool Network::initialize() {
#ifdef _WIN32
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        return false;
    }
#endif
    initialized = true;
    return true;
}

void Network::cleanup() {
    if (initialized) {
#ifdef _WIN32
        WSACleanup();
#endif
        initialized = false;
    }
}

socket_t Network::createSocket() {
    socket_t sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET_VALUE) {
        return INVALID_SOCKET_VALUE;
    }
    
    int opt = 1;
#ifdef _WIN32
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif
    
    return sock;
}

bool Network::bindSocket(socket_t sock, int port) {
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    
    int result = bind(sock, (struct sockaddr*)&addr, sizeof(addr));
    return result != SOCKET_ERROR_VALUE;
}

bool Network::listenSocket(socket_t sock, int backlog) {
    int result = listen(sock, backlog);
    return result != SOCKET_ERROR_VALUE;
}

socket_t Network::acceptConnection(socket_t sock, std::string& clientAddr) {
    struct sockaddr_in clientAddress;
    socklen_t clientLen = sizeof(clientAddress);
    
    socket_t clientSock = accept(sock, (struct sockaddr*)&clientAddress, &clientLen);
    
    if (clientSock != INVALID_SOCKET_VALUE) {
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &clientAddress.sin_addr, ip, INET_ADDRSTRLEN);
        clientAddr = std::string(ip);
    }
    
    return clientSock;
}

bool Network::connectToServer(socket_t sock, const std::string& host, int port) {
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, host.c_str(), &serverAddr.sin_addr) <= 0) {
        return false;
    }
    
    int result = connect(sock, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
    return result != SOCKET_ERROR_VALUE;
}

ssize_t Network::sendData(socket_t sock, const void* data, size_t length) {
    int flags = 0;
#ifdef MSG_NOSIGNAL
    flags = MSG_NOSIGNAL;
#endif
    return send(sock, (const char*)data, length, flags);
}

ssize_t Network::receiveData(socket_t sock, void* buffer, size_t length) {
    return recv(sock, (char*)buffer, length, 0);
}

void Network::closeSocket(socket_t sock) {
    if (sock != INVALID_SOCKET_VALUE) {
        closesocket(sock);
    }
}

std::string Network::getLastError() {
#ifdef _WIN32
    int error = WSAGetLastError();
    char buffer[256];
    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                   NULL, error, 0, buffer, sizeof(buffer), NULL);
    return std::string(buffer);
#else
    return std::string(strerror(errno));
#endif
}
