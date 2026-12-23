# P2P File Share — learning scaffold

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

## Your first exercise

Implement only the connection portion of `receive_one` and `send_one` in
`src/transfer.cpp`. Bind the receiver to `127.0.0.1` for this exercise and allow
only loopback destinations in the sender. Use two terminal windows on one machine.

1. Write a small move-only RAII socket owner. Think through who closes a socket
   when a later system call fails.
2. In the receiver, call `socket`, `bind`, `listen`, and `accept`.
3. In the sender, resolve the supplied host with `getaddrinfo`, then connect.
4. Exchange a fixed greeting. Handle partial writes, interrupted calls, EOF,
   and disconnects. Prevent a broken connection from terminating the process via
   SIGPIPE using the appropriate macOS/Linux mechanism.
5. Close both sides cleanly. Print success only after receiving the expected greeting.

Example invocation after you implement the exercise:

```sh
# Terminal 1: create received/ first.
./build/p2p-share receive 45454 ./received

# Terminal 2: use an existing sample file; this exercise need not send its contents yet.
./build/p2p-share send 127.0.0.1 45454 ./sample.txt
```

Before adding file transfer, explain these questions in your own words:

- What does `accept` return, and how is it different from the listening socket?
- Why can one `send` require several `recv` calls?
- What does `recv` returning zero mean?
- How will you distinguish an incomplete file from a completed file?

Then implement bounded metadata framing, acceptance, and binary streaming as
described in `docs/ROADMAP.md`. Keep file buffers fixed-size rather than reading
the entire file into memory. Verify received files byte for byte, including empty
files and binary files containing zero bytes. Interrupt a sender mid-transfer and
check that the receiver reports failure and does not publish a completed file.

## Structure

- `src/main.cpp`: command dispatch and validated port parsing, already implemented.
- `include/p2p/transfer.hpp`: initial sender/receiver interface.
- `src/transfer.cpp`: implementation exercises.
- `docs/ROADMAP.md`: reordered milestones and product decisions.

Keep the core independent of Qt. Discovery will eventually tell the sender which
address to connect to; the first version accepts an address manually.
