#include <stdexcept>
#include "Socket.hpp"
#include <unistd.h>     // for close()

Socket::Socket(addrinfo* result) {
    // Create a socket using the address information
    sockfd = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (sockfd < 0)
        throw(std::runtime_error("socket creation failed"));

    // Give the socket its address: "this socket answers at 127.0.0.1:5555", Returns 0 if it worked, -1 if not
    if (bind(sockfd, result->ai_addr, result->ai_addrlen) < 0) 
    {
        close(sockfd); // Close the socket if bind fails
        throw(std::runtime_error("bind failed"));
    }
}

Socket::~Socket() {
    // Close the socket when the object is destroyed
    close(sockfd);
}

int Socket::getSockfd() const { return sockfd; }