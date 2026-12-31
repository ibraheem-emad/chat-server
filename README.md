# Chat Server

A multi-client TCP chat server in C++ for Linux. Work in progress.

A practice project for Linux system programming, networking, multithreading and automated testing.
It is a server only: you connect with a terminal tool such as `nc`.

## Planned features

- [x] Echo server for one client
- [x] Many clients at once
- [x] Usernames, chat rooms and private messages
- [x] Clean handling of disconnects and bad input
- [ ] Automated tests with pytest
- [ ] Automatic builds with GitHub Actions
- [ ] Native windows support through winsock library

## Requirements

Linux, or Windows with WSL (Ubuntu).

```
sudo apt install g++ cmake gdb
```

## Building

Set up once:

```
cmake -B build -DCMAKE_BUILD_TYPE=Debug
```

Build after every change:

```
cmake --build build
```

## Running

```
./build/chat_server
```

## Special thanks to

- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- [LearnCpp](https://www.learncpp.com/)