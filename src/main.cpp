#include <iostream>
#include <stdexcept>     // std::runtime_error
#include <sys/socket.h>  // AF_INET, SOCK_STREAM
#include <netdb.h>       // getaddrinfo, freeaddrinfo, gai_strerror, addrinfo
#include "Socket.hpp"
#include <thread>
#include <vector>
#include "Client.hpp"
#include <memory>
#include <mutex>
#include <functional>
#include <utility>

constexpr const char* IP = "127.0.0.1";  // the IP address to bind to
constexpr const char* PORT = "5555";     // the port to bind to
constexpr int BACKLOG = 20;              // how many connections can wait to be accepted

void serveClient(std::shared_ptr<Client> client, std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx) {
    client->receiveText(clients, clients_mtx);                // waits until this person leaves

    std::lock_guard lock(clients_mtx);           // take the key
    for (std::size_t i = 0; i < clients.size(); i++) {
    if (clients[i] == client) {                  // is this the one who left?
        clients.erase(clients.begin() + i);      // remove number i
        break;
    }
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
        std::vector<std::shared_ptr<Client>> clients;
        std::mutex clients_mtx;

        while(1) {
            std::shared_ptr<Client> client = std::make_shared<Client>(Socket(accept(sock.getSockfd(), nullptr, nullptr)));
            {
                std::lock_guard lock(clients_mtx);
                clients.push_back(client);
                threads.push_back(std::thread(serveClient, client, std::ref(clients), std::ref(clients_mtx)));
            }
            std::cout << "someone connected!\n";
        }                                                                 

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        freeaddrinfo(result); // free the allocated memory before exiting
        return 1;
    }

    freeaddrinfo(result);

    return 0;
}