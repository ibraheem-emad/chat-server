#include <iostream>
#include <stdexcept>     // std::runtime_error
#include <sys/socket.h>  // AF_INET, SOCK_STREAM
#include <netdb.h>       // getaddrinfo, freeaddrinfo, gai_strerror, addrinfo
#include "Socket.hpp"
#include <string>
#include <string_view>
#include <thread>
#include <vector>

constexpr const char* IP = "127.0.0.1";  // the IP address to bind to
constexpr const char* PORT = "5555";     // the port to bind to
constexpr int BACKLOG = 20;              // how many connections can wait to be accepted

void sender(int sockfd, std::string_view buffer) {
    ssize_t sent = send(sockfd, buffer.data(), buffer.length(), 0);                              // send() sends data to the socket, sent stores the number of bytes sent
    if (sent == -1) throw(std::runtime_error("send failed"));
}

void receiver(Socket sock) {
    try {
        while(1) {
            std::string buffer(1024, '\0');                                                      // buffer to hold received data from recv()
            ssize_t received = recv(sock.getSockfd(), buffer.data(), buffer.length(), 0);        // recv() waits for data to be sent to the socket, recived stores the number of bytes received
            if (received == -1) throw(std::runtime_error("recv failed"));                        // error case
            else if (received == 0) {                                                            // connection closed by the client
                std::cout << "client disconnected\n";
                break;
            }
            std::cout << "received data: " << std::string_view(buffer.data(), received);         // print the received data only


            sender(sock.getSockfd(), std::string_view(buffer.data(), received));                 // send the received data back to the client
        }
    } catch (const std::exception& e) {
        std::cerr << "Error in receiver: " << e.what() << "\n";
    }
}

int main() {

    

    addrinfo hints{};                        // Prepare a "hints" structure to tell Linux what we want
    hints.ai_family = AF_INET;               // IPv4, like 127.0.0.1 (AF_INET6 = IPv6, like ::1)
    hints.ai_socktype = SOCK_STREAM;         // reliable slow connection(TCP) (SOCK_DGRAM = UDP, faster but can lose messages)

    addrinfo* result = nullptr;              // an empty pointer function getaddrinfo will point it at the answer

    // getaddrinfo asks Linux to prepare the address, "127.0.0.1" = this computer, "5555" = the port
    // status is 0 if it worked, anything else is an error code.
    if (int status = getaddrinfo(IP, PORT, &hints, &result); status != 0) {
        std::cerr << "getaddrinfo failed: " << gai_strerror(status) << "\n"; // gai_strerror turns the code into readable text.
        return 1;  
    }

    std::cout << "address is ready\n";

    try {
        Socket sock(result);
        std::cout << "socket created and bound successfully!!!\n";
        
        if(listen(sock.getSockfd(), BACKLOG) < 0) {                          // listen() tells the socket to start listening for incoming connections
            throw(std::runtime_error("listen failed"));
        }

        std::vector<std::thread> threads;

        while(1) {
            Socket client( accept( sock.getSockfd() , nullptr, nullptr) );   // accept() waits for a connection, and returns a new socket for that connection
            std::cout << "someone connected!\n";                             // nc 127.0.0.1 5555 for test in a seperate terminal window
            threads.push_back(std::thread(receiver, std::move(client)));     // move the client socket into a thread to be proccessed on its own and letting other clients connect to the server
        }                                                                       

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        freeaddrinfo(result); // free the allocated memory before exiting
        return 1;
    }

    freeaddrinfo(result);

    return 0;
}