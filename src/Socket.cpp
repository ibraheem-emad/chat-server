#include <stdexcept>
#include "Socket.hpp"
#include <unistd.h>     // for close()

Socket::Socket(addrinfo* result) {
    // Create a socket using the address information
    sockfd = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (sockfd < 0) throw(std::runtime_error("socket creation failed"));

    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &ON, sizeof(int)); // Allow the socket to be reused immediately after the program exits

    // Give the socket its address: "this socket answers at the given address", Returns 0 if it worked, -1 if not
    if (bind(sockfd, result->ai_addr, result->ai_addrlen) < 0) 
    {
        close(sockfd); // Close the socket if bind fails
        throw(std::runtime_error("bind failed"));
    }
}

// creates a socket for other user connrcting with us, accept() returns a new file descriptor for that connection
Socket::Socket(int fd){ 
    sockfd = fd;
    if (sockfd < 0) throw(std::runtime_error("invalid socket"));
}

Socket::~Socket() {
    // Close the socket when the object is destroyed
    if (sockfd != -1) close(sockfd);
}

Socket::Socket(Socket&& other) noexcept {
    sockfd = other.sockfd;
    other.sockfd = -1;
}

int Socket::getSockfd() const { return sockfd; }