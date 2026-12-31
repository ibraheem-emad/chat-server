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
#include <poll.h>
#include <sys/signalfd.h>
#include <csignal>

constexpr const char* IP = "127.0.0.1";  // the IP address to bind to
constexpr const char* PORT = "5555";     // the port to bind to
constexpr int BACKLOG = 20;              // how many connections can wait to be accepted

void serveClient(std::shared_ptr<Client> client, std::vector<std::shared_ptr<Client>>& clients, std::mutex& clients_mtx, std::vector<std::thread::id>& joinable_threads, std::mutex& joinable_mtx) { // I'm flying Jack!

    client->receiveText(clients, clients_mtx);                // waits until this person leaves
    client->announceLeave(clients, clients_mtx);              // announce that a user left if they have a name

    std::unique_lock joinable_lock(joinable_mtx);
    joinable_threads.push_back(std::this_thread::get_id());
    joinable_lock.unlock();

    std::lock_guard clients_lock(clients_mtx);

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
        std::vector<std::thread::id> joinable_threads;
        std::mutex clients_mtx;
        std::mutex joinable_mtx;

        sigset_t signals;                                         // a list of all signals from linux
        sigemptyset(&signals);                                    // perpares the list to be actually used
        sigaddset(&signals, SIGINT);                              // SIGINT: Ctrl+c shutdown signal
        sigaddset(&signals, SIGTERM);                             // SIGTERM: kill process
        pthread_sigmask(SIG_BLOCK, &signals, nullptr);            // SIG_BLOCK: don't let the terminate signals take action immediatly, nullptr: not interested in what was already blocked before this
        Socket signal_fd(signalfd(-1, &signals, 0));              // turn the signals into an fd that poll can watch, -1: make a new one, not edit an existing one. Not a real socket, wrapped so it closes itself

        // threads take the role of poll for the most part, but main waits for two things: a new user, or being told to stop
        pollfd main_loop_fds[2]{};

        main_loop_fds[0].fd = sock.getSockfd();                   // where: the server's socket
        main_loop_fds[0].events = POLLIN;                         // what: a new user is connecting

        main_loop_fds[1].fd = signal_fd.getSockfd();              // where: the signalfd
        main_loop_fds[1].events = POLLIN;                         // what: Ctrl+C or kill

        while(1) {


            if (poll(main_loop_fds, 2, -1) == -1) continue;       // 2: number of fds we watch, firs -1: time limit(none), second -1: poll answered with fail, try again
            // op &         HUP  ERR  OUT  PRI  IN
            // revents  =   0    0    0    0    1      something came in
            // POLLIN   =   0    0    0    0    1      only the IN switch
            if (main_loop_fds[1].revents & POLLIN) break;         // & returns a number, anything that's not 0 is true

            // poll woke up and it wasn't the signalfd, so it's the listening socket: accept the new user
            std::shared_ptr<Client> client = std::make_shared<Client>(Socket(accept(sock.getSockfd(), nullptr, nullptr)));
            {
                std::lock_guard lock(clients_mtx);
                clients.push_back(client);
                threads.push_back(std::thread(serveClient, client, std::ref(clients), std::ref(clients_mtx), std::ref(joinable_threads), std::ref(joinable_mtx)));
            }
            std::cout << "someone connected!\n";
            
            std::lock_guard joinable_lock(joinable_mtx);
            for(std::thread::id j : joinable_threads)
                for(std::size_t t{0}; t < threads.size(); t++)
                    if(j == threads[t].get_id())
                    {
                        threads[t].join();
                        threads.erase(threads.begin() + t);
                        std::cout << "joined a thread, " << threads.size() << " left\n";
                        break;
                    }
            joinable_threads.clear();

        }

        std::cout << "\nshutting down...\n";

        std::unique_lock clients_lock(clients_mtx);
        for(std::shared_ptr<Client> client : clients) shutdown(client->getSockfd(), SHUT_RDWR);             // hang up, their recv returns 0 and their thread ends the usual way
        clients_lock.unlock();                                                                              // the threads need this lock to leave, so let go before waiting for them

        for(std::thread& t : threads) t.join();                                                             // the users are hung up wait for their threads to clean up and end

    } catch (const std::exception& e) {
        
        std::cerr << "Error: " << e.what() << "\n";
        freeaddrinfo(result); // free the allocated memory before exiting
        return 1;

    }

    freeaddrinfo(result);

    return 0;
}