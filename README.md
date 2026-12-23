# P2P File Share

A C++17 project for offline file transfer between POSIX computers on the same LAN.
Start with a terminal interface and blocking POSIX sockets; add Qt later.
The command-line shell builds, but the transfer functions deliberately throw until
you implement them. No sockets are opened by this scaffold.

## Build

With CMake and a C++17 compiler installed:

```sh
cmake -S . -B build
cmake --build build
./build/p2p-share --help
```

Alternatively, on Linux or macOS with a C++17 compiler:

```sh
mkdir -p build
c++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp src/transfer.cpp -o build/p2p-share
./build/p2p-share --help
```


