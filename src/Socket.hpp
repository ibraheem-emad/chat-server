#pragma once

#include <sys/socket.h>
#include <netdb.h>

class Socket {
public:
    Socket(addrinfo* result);
    ~Socket();
    Socket& operator=(int fd) = delete; // Prevent assignment from an int to a Socket object
    int getSockfd() const; // Getter for the socket's file descriptor
    
private:
    int sockfd; //socket's file descriptor
};