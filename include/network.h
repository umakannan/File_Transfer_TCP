#ifndef NETWORK_H
#define NETWORK_H

#include <string>
#include <cstdint>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET socket_t;
    #define INVALID_SOCKET_VALUE INVALID_SOCKET
    #define SOCKET_ERROR_VALUE SOCKET_ERROR
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    typedef int socket_t;
    #define INVALID_SOCKET_VALUE -1
    #define SOCKET_ERROR_VALUE -1
    #define closesocket close
#endif

class Network {
public:
    Network();
    ~Network();
    
    bool initialize();
    void cleanup();
    
    socket_t createSocket();
    bool bindSocket(socket_t sock, int port);
    bool listenSocket(socket_t sock, int backlog = 5);
    socket_t acceptConnection(socket_t sock, std::string& clientAddr);
    bool connectToServer(socket_t sock, const std::string& host, int port);
    
    ssize_t sendData(socket_t sock, const void* data, size_t length);
    ssize_t receiveData(socket_t sock, void* buffer, size_t length);
    
    void closeSocket(socket_t sock);
    
    std::string getLastError();

private:
    bool initialized;
};

#endif
