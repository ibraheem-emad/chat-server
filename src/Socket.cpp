#include <stdexcept>
#include "Socket.hpp"
#include <unistd.h>     // for close()
#include <sys/socket.h>

Socket::Socket(addrinfo* result) : sockfd(socket(result->ai_family, result->ai_socktype, result->ai_protocol))
{
    if (sockfd < 0) throw std::runtime_error("socket creation failed");

    // linux keeps the port busy for about a minute after the server stops
    // This lets us restart right away instead of getting "bind failed"
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &ON, sizeof(int));

    // Give the socket its address, returns 0 if it worked, -1 if not
    if (bind(sockfd, result->ai_addr, result->ai_addrlen) < 0) {
        close(sockfd); // the destructor doesn't run when a constructor throws
        throw std::runtime_error("bind failed");
    }
}

// creates a socket for other user connrcting with us, accept() returns a new file descriptor for that connection
Socket::Socket(int fd) : sockfd(fd) {
    if (sockfd < 0) throw std::runtime_error("invalid socket");
}

// Close the socket when the object is destroyed
Socket::~Socket() { if (sockfd != -1) close(sockfd); }

Socket::Socket(Socket&& other) noexcept : sockfd(other.sockfd) { other.sockfd = -1; }

int Socket::getSockfd() const { return sockfd; }