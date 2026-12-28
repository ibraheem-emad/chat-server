#pragma once

#include "Socket.hpp"
#include <string_view>
#include <vector>
#include <memory>
#include <mutex>

class Client {
public:
    
    explicit Client(Socket socket);
    int getSockfd() const;
    void receiveText(std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx);
    void sendText(std::string_view buffer, std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx);

    
private:
    Socket socket;
    std::mutex msg_mtx;  // so user don't get messaged by 2 people simultaneously, mangling the message
};