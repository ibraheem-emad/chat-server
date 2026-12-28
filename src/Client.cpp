#include "Client.hpp"
#include <utility>
#include <stdexcept>
#include <iostream>
#include <string>

Client::Client(Socket socket) : socket(std::move(socket)) {}

int Client::getSockfd() const{ return socket.getSockfd(); }

void Client::receiveText() {
    try {
        while(1) {
            std::string buffer(1024, '\0');                                                      // buffer to hold received data from recv()
            ssize_t received = recv(getSockfd(), buffer.data(), buffer.length(), 0);        // recv() waits for data to be sent to the socket, recived stores the number of bytes received
            if (received == -1) throw(std::runtime_error("recv failed"));                        // error case
            else if (received == 0) {                                                            // connection closed by the client
                std::cout << "client disconnected\n";
                break;
            }
            std::cout << "received data: " << std::string_view(buffer.data(), received);         // print the received data only


            sendText(std::string_view(buffer.data(), received));                 // send the received data back to the client
        }
    } catch (const std::exception& e) {
        std::cerr << "Error in receiver: " << e.what() << "\n";
    }
}

void Client::sendText(std::string_view buffer){
    ssize_t sent = send(getSockfd(), buffer.data(), buffer.length(), 0);                              // send() sends data to the socket, sent stores the number of bytes sent
    if (sent == -1) throw(std::runtime_error("send failed"));
}