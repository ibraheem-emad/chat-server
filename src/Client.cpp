#include "Client.hpp"
#include <utility>
#include <stdexcept>
#include <iostream>
#include <cctype>
#include <sys/socket.h>

Client::Client(Socket socket) : socket(std::move(socket)) {}

int Client::getSockfd() const{ return socket.getSockfd(); }

std::string Client::getUsername(){ return username;}


std::pair<std::string, std::string> Client::parseLine(std::string_view line){

    std::string command {line.substr(0, line.find(' '))};
    std::string text {line.substr(line.find(' ') + 1)};
    return std::pair<std::string, std::string> (command, text);
}

void Client::receiveText(std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx) {
    try {
        std::string pending;                                     // the pieces wait here, outside the while
        while(1) {
            std::string buffer(1024, '\0');
            ssize_t received = recv(getSockfd(), buffer.data(), buffer.length(), 0);         
            if (received == -1) throw(std::runtime_error("recv failed"));
            else if (received == 0) {
                std::cout << "client disconnected\n";
                break;
            }

            pending.append(buffer.data(), received);             // recv move data in chuncks, we loop until we get full line and recv freezes or client disconnects

            std::size_t end = pending.find('\n');                // is there a whole line in the pile?
            while (end != std::string::npos) {
                std::string line = pending.substr(0, end);       // not copying \n intentionally because it breaks some stuff, easy to put back when needed "text += "\n";"
                pending.erase(0, end + 1);                       // remove it from the pile
                std::cout << "received line: " << line << "\n";
                processLine(std::string_view(line), clients, clients_mtx);
                end = pending.find('\n');                        // maybe there's another one
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error in receiver: " << e.what() << "\n";
    }
}

void Client::processLine(std::string_view line, std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx) {

    auto [command, text] = parseLine(line); // std::pair
    if(command == "MSG")
    {
        std::unique_lock msg_lock(msg_mtx, std::defer_lock);
        std::string err_msg = "Choose a username with 'NAME' first\n";
        if(username.empty()) { 
            msg_lock.lock();
            send(getSockfd(), err_msg.data() , err_msg.length(), 0);
            return;
        }
        text += "\n";  // this silly line caused way too much pain to be put here :D
        
        // sending speed is affected by user's connection, copy everything so they do it at their pace without the entire server waits for them
        std::unique_lock clients_lock(clients_mtx);
        std::vector<std::shared_ptr<Client>> copy = clients;
        clients_lock.unlock();
        for(std::shared_ptr<Client> client : copy){                                                // send message to every client 
            if(client.get() == this) continue;                                                     // avoid echo
            std::lock_guard client_msg_lock(client->msg_mtx);
            ssize_t sent = send(client->getSockfd(), text.data(), text.length(), 0);           // send() sends data to the given fd, sent stores the number of bytes sent
            if (sent == -1) continue;
        }
    } else if(command == "NAME") {

        std::unique_lock msg_lock(msg_mtx, std::defer_lock);
        std::string err_msg = "Invalid name\n";
        bool validChars = true;
        for(char c : text) if(!std::isalnum(static_cast<unsigned char>(c)) && !(c == '_')) {validChars = false; break;}
        if(text.empty() || text.length() > 16 || !validChars) {
            msg_lock.lock();
            send(getSockfd(), err_msg.data() , err_msg.length(), 0);
            return; 
        }

        err_msg = "Username already taken!\n";
        std::unique_lock clients_lock(clients_mtx);
        for(std::shared_ptr<Client> client : clients)
            if(client->getUsername() == text)
            {
                clients_lock.unlock();
                msg_lock.lock();
                send(getSockfd(), err_msg.data() , err_msg.length(), 0);
                return;
            }
        username = text;
        clients_lock.unlock();
        std::string success_msg = "your username is: " + text + "\n";
        msg_lock.lock();
        send(getSockfd(), success_msg.data() , success_msg.length(), 0);
        return;

    } else if(command == "PRIV"){
        std::unique_lock msg_lock(msg_mtx, std::defer_lock);
        std::string err_msg = "Choose a username with 'NAME' first\n";
        if(username.empty()) {
            msg_lock.lock();
            send(getSockfd(), err_msg.data() , err_msg.length(), 0);
            return;
        }
        auto [target, message] = parseLine(text);
        message += "\n";
        
        // sending speed is affected by user's connection, copy everything so they do it at their pace without the entire server waits for them
        std::unique_lock clients_lock(clients_mtx);
        for(std::shared_ptr<Client> client : clients)
            if(client->getUsername() == target) {
                clients_lock.unlock();
                std::lock_guard client_msg_lock(client->msg_mtx);
                send(client->getSockfd(), message.data(), message.length(), 0);
                return;
            }
        clients_lock.unlock();
        err_msg = "no user with this username\n";
        msg_lock.lock();
        send(getSockfd(), err_msg.data(), err_msg.length(), 0);
    }
}