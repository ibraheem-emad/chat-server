#pragma once

#include <sys/socket.h>
#include <netdb.h>

class Socket {
public:
    Socket(addrinfo* result);
    explicit Socket(int fd);
    ~Socket();
    Socket(Socket&& other) noexcept;
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    int getSockfd() const; // Getter for the socket's file descriptor
    static constexpr int ON = 1; // some old functions need this to turn on options because they only accept addresses like SO_REUSEADDR
    static constexpr int OFF = 0; // same reason
    
private:
    int sockfd; //socket's file descriptor
};