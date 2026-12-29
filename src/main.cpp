#include "p2p/transfer.hpp"
#include "p2p/peer_discovery.hpp"

#include <charconv>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

std::uint16_t parse_port(std::string_view text)
{
    unsigned int value = 0;

    auto result = std::from_chars(text.data(), text.data() + text.size(), value);

    if (result.ec != std::errc{} || result.ptr != text.data() + text.size() || value == 0 || value > 65535)
    {
        throw std::invalid_argument("port must be an integer from 1 to 65535");
    }

    return static_cast<std::uint16_t>(value);
}

void usage(std::ostream& out)
{
    out << "Usage:\n"
        << "  p2p-share receive <port> <output-directory>\n"
        << "  p2p-share send <host> <port> <file>\n"
        << "  p2p-share discover <device-id> <device-name> <tcp-port>\n";
}

}

int main(int argc, char* argv[])
{
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--help")
        {
            usage(std::cout);
            return 0;
        }

        if (argc == 4 && std::string_view(argv[1]) == "receive")
        {
            p2p::listen_and_receive_file(parse_port(argv[2]), argv[3]);
        }
        else if (argc == 5 && std::string_view(argv[1]) == "send")
        {
            p2p::connect_and_send_file(argv[2], parse_port(argv[3]), argv[4]);
        }
        else if (argc == 5 && std::string_view(argv[1]) == "discover")
        {
            p2p::DeviceInfo local_device{};
            local_device.id = argv[2];
            local_device.name = argv[3];
            local_device.tcp_port = parse_port(argv[4]);

            p2p::run_peer_discovery(local_device);
        }
        else {
            usage(std::cerr);
            return 1;
        }

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "p2p-share: " << error.what() << '\n';
        return 2;
    }
}