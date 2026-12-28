#include "Client.hpp"
#include <utility>
#include <stdexcept>
#include <iostream>
#include <string>
#include <sys/socket.h>

Client::Client(Socket socket) : socket(std::move(socket)) {}

int Client::getSockfd() const{ return socket.getSockfd(); }

void Client::receiveText(std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx) {
    try {
        while(1) {
            std::string buffer(1024, '\0');                                                      // buffer to hold received data from recv()
            ssize_t received = recv(getSockfd(), buffer.data(), buffer.length(), 0);             // recv() waits for data to be sent to the socket, recived stores the number of bytes received
            if (received == -1) throw(std::runtime_error("recv failed"));                        // error case
            else if (received == 0) {                                                            // connection closed by the client
                std::cout << "client disconnected\n";
                break;
            }
            std::cout << "received data: " << std::string_view(buffer.data(), received);         // print the received data only


            sendText(std::string_view(buffer.data(), received), clients, clients_mtx);           // send the received data back to the client
        }
    } catch (const std::exception& e) {
        std::cerr << "Error in receiver: " << e.what() << "\n";
    }
}

void Client::sendText(std::string_view buffer, std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx) {
    std::unique_lock lock(clients_mtx);
    // sending speed is affected by user's connection, copy everything so they do it at their pace without the entire server waits for them
    std::vector<std::shared_ptr<Client>> copy = clients;
    lock.unlock();
    for(std::shared_ptr<Client> client : copy){                                                // send message to every client 
        if(client.get() == this) continue;                                                     // avoid echo
        std::lock_guard msg_lock(client->msg_mtx);
        ssize_t sent = send(client->getSockfd(), buffer.data(), buffer.length(), 0);           // send() sends data to the given fd, sent stores the number of bytes sent
        if (sent == -1) continue;
    }
}