#pragma once

#include "Socket.hpp"
#include <string_view>
#include <vector>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

class Client {
public:
    
    explicit Client(Socket socket);
    int getSockfd() const;
    void receiveText(std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx);
    bool processLine(std::string_view buffer, std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx);
    std::pair<std::string, std::string> parseLine();
    std::string getUsername();
    std::pair<std::string, std::string> parseLine(std::string_view line);
    std::string getRoom();
    void setRoom(std::string room);
    void announceLeave(std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx);
    
private:
    Socket socket;
    std::mutex msg_mtx;  // so user don't get messaged by 2 people simultaneously, mangling the message
    std::string username;
    std::string room = "lobby";
};