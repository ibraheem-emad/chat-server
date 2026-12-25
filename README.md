# Chat Server

A multi-client TCP chat server in C++ for Linux. Work in progress.

network programming, multithreading and automated testing practice project.
It is a server only: you connect with a terminal tool such as `nc`.

## Planned features

- [ ] Echo server for one client
- [ ] Many clients at once
- [ ] Usernames, chat rooms and private messages
- [ ] Clean handling of disconnects and bad input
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