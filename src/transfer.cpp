#include "p2p/transfer.hpp"


namespace p2p {


bool send_all_bytes(int fd, const void* data, std::size_t length)
{

    const char* convertedData = static_cast<const char*>(data);
    size_t sent = 0;


    while (sent < length)
    {
        ssize_t n = send(fd, convertedData + sent, length - sent, 0);

        if (n > 0)
        {
            sent += static_cast<std::size_t>(n);
        }

        else if (n == -1 &&  errno == EINTR)
        {

            continue;

        }

        else
        {
            return false;
        }

    }


    return true;

}
bool recv_exact_bytes(int fd, void* buffer, std::size_t length)
{

    char* convertedBuffer = static_cast<char*>(buffer);
    size_t received = 0;

    while (received < length)
    {
        ssize_t bytesWritten = recv(fd, convertedBuffer+received, length-received, 0);


        if (bytesWritten > 0)
        {
            received = static_cast<std::size_t>(bytesWritten);
        }

        else if (bytesWritten == -1 && errno == EINTR)
        {
            continue;
        }

        else
        {
            return false;
        }
    }



    return true;
}


void receive_one_file(std::uint16_t port, const std::filesystem::path& output_directory) {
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

    std::uint32_t network_length{}; // 4 bytes (32bit)

    if (!recv_exact_bytes(peer_fd, &network_length, sizeof(network_length)))

        {
        std::cerr << "Failed to receive message length\n";
        close(peer_fd);
        close(receiver_fd);
        return;
        }

    // Decode the length
    std::uint32_t message_length = ntohl(network_length);

    // Validate the peer's value BEFORE allocating the requested buffer.
    if (message_length > 4096) {
        std::cerr << "Message too large\n";
        close(peer_fd);
        close(receiver_fd);
        return;
    }

    std::string message(message_length, '\0');

    if (!recv_exact_bytes(peer_fd, message.data(), message.size())) {
        std::cerr << "Failed to receive complete message payload\n";
        close(peer_fd);
        close(receiver_fd);
        return;
    }

    std::cout << "Received: " << message << '\n';

    close(peer_fd);
    close(receiver_fd);


}

void send_one_file(const std::string& host, std::uint16_t port,
              const std::filesystem::path& file) {
    // TODO 1: Open a regular file, resolve the loopback host, and connect.
    // TODO 2: Send the framed metadata, handling short writes.
    // TODO 3: Wait for the receiver's accept/reject response.
    // TODO 4: Stream the file using a fixed-size buffer; handle premature EOF.
    // TODO 5: Wait for a completion response before reporting success.


    //setup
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

    std::string message;
    std::cout << "Message: ";
    std::getline(std::cin, message);

    // Validate the size of the message
    if (message.size() > 4096) {
        std::cerr << "Message too large\n";
        close(sender_fd);
        return;
    }

    std::uint32_t network_length = htonl(static_cast<std::uint32_t>(message.size()));

    //  send the 4-byte length field first
    if (!send_all_bytes(sender_fd, &network_length, sizeof(network_length)))
        {
        std::cerr << "Failed to send message length\n";
        close(sender_fd);
        return;
        }

    //  send the message payload
    if (!send_all_bytes(sender_fd, message.data(), message.size())) {
        std::cerr << "Failed to send message payload\n";
        close(sender_fd);
        return;
    }

    std::cout << "Message sent\n";
    close(sender_fd);


}

}  // namespace p2p
