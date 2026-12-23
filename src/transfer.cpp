#include "p2p/transfer.hpp"
#include <sys/socket.h>  // socket, bind, listen, accept, connect
#include <netinet/in.h>  // sockaddr_in, htons
#include <arpa/inet.h>   // inet_pton
#include <unistd.h>      // close
#include <iostream>     // std::cout
#include <cstdio>       // perror

namespace p2p {

void receive_one(std::uint16_t port, const std::filesystem::path& output_directory) {
    // TODO 1: Create a socket, bind to 127.0.0.1, listen, then accept one peer. <COMPLETE>
    // TODO 2: Read and validate the framed metadata (see docs/ROADMAP.md).
    // TODO 3: Ask for acceptance before creating an output file or reading its body.
    // TODO 4: Receive exactly the advertised bytes into a temporary file.
    // TODO 5: Publish the completed file without overwriting an existing file.
    // Own every socket with RAII so exceptions also close descriptors.

    int receiver_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (receiver_fd < 0) {
        perror("receiver socket failed");
        return;
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);

    bind(receiver_fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address));

    if (listen(receiver_fd, SOMAXCONN) < 0) {
        perror("listen failed");
        close(receiver_fd);
        return;
    }

    int peer_fd = accept(receiver_fd, nullptr, nullptr);

    if (peer_fd < 0) {
        perror("accept failed");
        close(receiver_fd);
        return;
    }

    std::cout << "Sender connected!\n";

    close(peer_fd);
    close(receiver_fd);



}

void send_one(const std::string& host, std::uint16_t port,
              const std::filesystem::path& file) {
    // TODO 1: Open a regular file, resolve the loopback host, and connect.
    // TODO 2: Send the framed metadata, handling short writes.
    // TODO 3: Wait for the receiver's accept/reject response.
    // TODO 4: Stream the file using a fixed-size buffer; handle premature EOF.
    // TODO 5: Wait for a completion response before reporting success.

    int sender_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sender_fd < 0) {
        perror("sender socket failed");
        return;
    }
    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &receiver.sin_addr);

    if (connect(sender_fd,reinterpret_cast<const sockaddr*>(&receiver),sizeof(receiver)) < 0)
    {
        perror("connect failed");
        close(sender_fd);
        return;
    }

    std::cout << "Connected to receiver!\n";

    close(sender_fd);



}

}  // namespace p2p
