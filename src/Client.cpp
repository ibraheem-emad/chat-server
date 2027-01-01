#include "Client.hpp"
#include <utility>
#include <stdexcept>
#include <iostream>
#include <cctype>
#include <sys/socket.h>

Client::Client(Socket socket) : socket(std::move(socket)) {}

int Client::getSockfd() const{ return socket.getSockfd(); }
std::string Client::getUsername() { return username;}
std::string Client::getRoom() { return room; }
void Client::setRoom(std::string room) { this->room = room; }

void Client::announceLeave(std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx){

    if(username.empty()) return;
    std::unique_lock clients_lock(clients_mtx);
    std::vector<std::shared_ptr<Client>> copy;
    for(std::shared_ptr<Client> client : clients) if(client.get() != this && this->room == client->room) copy.push_back(client);
    clients_lock.unlock();
    std::string quit_announce = username + " has left :(\n";
    for(std::shared_ptr<Client> client : copy){
        std::lock_guard client_msg_lock(client->msg_mtx);
        ssize_t sent = send(client->getSockfd(), quit_announce.data(), quit_announce.length(), MSG_NOSIGNAL | MSG_DONTWAIT);    // send() sends data to the given fd, sent stores the number of bytes sent
        if (sent == -1) continue;
    }

}

std::pair<std::string, std::string> Client::parseLine(std::string_view line){

    std::size_t space = line.find(' ');
    if(space == std::string::npos)               // no space, they typed only the command
        return {std::string(line), ""};

    std::string command {line.substr(0, space)};
    std::string text {line.substr(space + 1)};
    return {command, text};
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
                return;
            }
            
            pending.append(buffer.data(), received);             // recv move data in chuncks, we loop until we get full line and recv freezes or client disconnects

            std::size_t end = pending.find('\n');                // is there a whole line in the pile?
            while (end != std::string::npos) {
                std::string line = pending.substr(0, end);       // not copying \n intentionally because it breaks some stuff, easy to put back when needed "text += "\n";"
                pending.erase(0, end + 1);                       // remove it from the pile
                std::cout << "received line: " << line << "\n";
                if(!processLine(std::string_view(line), clients, clients_mtx)) return;
                end = pending.find('\n');                        // maybe there's another one
            }
            
            if (pending.length() > 1024) {                      // too long and still no \n
                std::string long_msg = "(ERR) The line is over 1024 characters limit\n";
                std::lock_guard msg_lock(msg_mtx);
                send(getSockfd(), long_msg.data(), long_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
                return;                                         // thy who limit test my trash code shall get kicked
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error in receiver: " << e.what() << "\n";
    }
}

bool Client::processLine(std::string_view line, std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx) { // true return == keep receiving, flase return = QUIT command detected

    if(line.empty()) return true;           // they only pressed Enter, keep listening
    auto [command, text] = parseLine(line); // std::pair
    for(char& c : command) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); // force the command to be all capitals
    if(command == "MSG")
    {
        std::unique_lock msg_lock(msg_mtx, std::defer_lock);
        std::string err_msg = "(ERR) Choose a username with 'NAME' first\n";
        if(username.empty()) { 
            msg_lock.lock();
            send(getSockfd(), err_msg.data() , err_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
            return true;
        }

        text = username + "(" + room + ")" + ": " + text + "\n";
        
        // sending speed is affected by user's connection, copy room members so they can send without holding the mutix hostage
        std::unique_lock clients_lock(clients_mtx);
        std::vector<std::shared_ptr<Client>> copy;
        for(std::shared_ptr<Client> client : clients) if(client.get() != this && this->room == client->room) copy.push_back(client);
        clients_lock.unlock();
        for(std::shared_ptr<Client> client : copy){                                                // send message to every client 
            std::lock_guard client_msg_lock(client->msg_mtx);
            ssize_t sent = send(client->getSockfd(), text.data(), text.length(), MSG_NOSIGNAL | MSG_DONTWAIT);    // send() sends data to the given fd, sent stores the number of bytes sent
            if (sent == -1) continue;
        }
        return true;
    } else if(command == "NAME") {

        std::unique_lock msg_lock(msg_mtx, std::defer_lock);
        std::string err_msg = "(ERR) Invalid name\n";
        bool validChars = true;
        for(char c : text) if(!std::isalnum(static_cast<unsigned char>(c)) && !(c == '_')) {validChars = false; break;}
        if(text.empty() || text.length() > 16 || !validChars) {
            msg_lock.lock();
            send(getSockfd(), err_msg.data() , err_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
            return true; 
        }

        err_msg = "(ERR) Username already taken!\n";
        std::unique_lock clients_lock(clients_mtx);
        for(std::shared_ptr<Client> client : clients)
            if(client->getUsername() == text)
            {
                clients_lock.unlock();
                msg_lock.lock();
                send(getSockfd(), err_msg.data() , err_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
                return true;
            }
        username = text;
        clients_lock.unlock();
        std::string success_msg = "your username is: " + text + "\n";
        msg_lock.lock();
        send(getSockfd(), success_msg.data() , success_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
        return true;

    } else if(command == "PRIV"){
        std::unique_lock msg_lock(msg_mtx, std::defer_lock);
        std::string err_msg = "(ERR) Choose a username with 'NAME' first\n";
        if(username.empty()) {
            msg_lock.lock();
            send(getSockfd(), err_msg.data() , err_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
            return true;
        }
        auto [target, message] = parseLine(text);

        message = username + "(PRIV): " + message + "\n";
        
        // sending speed is affected by user's connection, copy everything so they do it at their pace without the entire server waits for them
        std::unique_lock clients_lock(clients_mtx);
        for(std::shared_ptr<Client> client : clients)
            if(client->getUsername() == target) {
                clients_lock.unlock();
                std::lock_guard client_msg_lock(client->msg_mtx);
                send(client->getSockfd(), message.data(), message.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
                return true;
            }
        clients_lock.unlock();
        err_msg = "(ERR) no user with this username\n";
        msg_lock.lock();
        send(getSockfd(), err_msg.data(), err_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
        return true;
    } else if (command == "QUIT")
    {
        
        std::string quit_msg = "goodbye " + username + "\n";
        std::lock_guard msg_lock(msg_mtx);
        send(getSockfd(), quit_msg.data(), quit_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
        return false;

    } else if (command == "JOIN") {

        std::unique_lock msg_lock(msg_mtx, std::defer_lock);
        std::string err_msg = "(ERR) Choose a username with 'NAME' first\n";
        if(username.empty()) {
            msg_lock.lock();
            send(getSockfd(), err_msg.data() , err_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
            return true;
        }
        err_msg = "(ERR) Invalid room name\n";
        bool validChars = true;
        for(char c : text) if(!std::isalnum(static_cast<unsigned char>(c)) && !(c == '_')) {validChars = false; break;}
        if(text.empty() || text.length() > 16 || !validChars) {
            msg_lock.lock();
            send(getSockfd(), err_msg.data() , err_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
            return true; 
        }


        std::unique_lock clients_lock(clients_mtx);
        room = text;
        std::vector<std::shared_ptr<Client>> copy;
        for(std::shared_ptr<Client> client : clients) if(client.get() != this && this->room == client->room) copy.push_back(client);
        clients_lock.unlock();

        std::string success_msg = "you have joined room: " + text + "\n";
        msg_lock.lock();
        send(getSockfd(), success_msg.data(), success_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
        msg_lock.unlock();

        for(std::shared_ptr<Client> client : copy){
            std::string join_msg = username + " have joined this room\n";
            std::lock_guard client_msg_lock(client->msg_mtx);
            ssize_t sent = send(client->getSockfd(), join_msg.data(), join_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
            if (sent == -1) continue;
        }
        return true;

    } else { 
        
        std::string err_msg = "(ERR) the first word is not a known command\n";
        std::lock_guard msg_lock(msg_mtx);
        send(getSockfd(), err_msg.data(), err_msg.length(), MSG_NOSIGNAL | MSG_DONTWAIT);
        return true;
    }
}