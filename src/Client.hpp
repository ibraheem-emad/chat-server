#pragma once

#include "Socket.hpp"
#include <string_view>

class Client {
public:
    
    explicit Client(Socket socket);
    int getSockfd() const;
    void receiveText();
    void sendText(std::string_view buffer);

    
private:
    Socket socket;
};