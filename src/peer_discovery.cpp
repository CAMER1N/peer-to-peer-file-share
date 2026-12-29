#include "p2p/peer_discovery.hpp"
#include <cerrno>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <system_error>

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <charconv>


namespace p2p
{
    bool advertise_peer(int discovery_fd, const std::string& multicast_ip, std::uint16_t discovery_port,
        const DeviceInfo& local_device)
    {

        if (discovery_port == 0 || local_device.tcp_port == 0 ||
        local_device.id.size() != 36 || local_device.name.empty() ||
        local_device.name.size() > 63)

        {
            return false;

            }

        sockaddr_in destination{};
        destination.sin_family = AF_INET;
        destination.sin_port = htons(discovery_port);

        if (inet_pton(AF_INET, multicast_ip.c_str(), &destination.sin_addr) != 1)
            {
            std::cerr << "Invalid IPv4 address\n";
            return false;
            }


        // no struct padding.
        unsigned char packet[107]{};
        const char filter[4] = {'P', '2', 'P', '1'};

        std::memcpy(packet, filter, sizeof(filter));

        // TCP port encoded most significant byte first.
        packet[4] = static_cast<unsigned char>(local_device.tcp_port >> 8);
        packet[5] = static_cast<unsigned char>(local_device.tcp_port & 0xff);

        std::memcpy(packet + 6, local_device.id.data(), local_device.id.size());

        std::memcpy(packet + 43, local_device.name.data(), local_device.name.size());

        ssize_t sent = sendto(discovery_fd, packet, sizeof(packet), 0,
            reinterpret_cast<const sockaddr*>(&destination),  sizeof(destination));

        if (sent < 0) {
            std::perror("send failed");
            return false;
        }

        return static_cast<std::size_t>(sent) == sizeof(packet);

    }

    bool receive_peer(int discovery_fd, const std::string& self_id, Peer& peer)
{
    constexpr std::size_t packet_size = 107;

    unsigned char packet[packet_size + 1]{};

    sockaddr_in sender_addr{};
    socklen_t addr_len = sizeof(sender_addr);

    ssize_t received = recvfrom(discovery_fd, packet, sizeof(packet),
        0, reinterpret_cast<sockaddr*>(&sender_addr), &addr_len);

    if (received < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
        {
            std::perror("recv error");
        }

        return false;
    }

    // Validate size
    if (received != static_cast<ssize_t>(packet_size)) {
        return false;
    }

    const char filter[4] = {'P', '2', 'P', '1'};

    if (std::memcmp(packet, filter, sizeof(filter)) != 0) {
        return false;
    }

    const char* id = reinterpret_cast<const char*>(packet + 6);

    if (id[36] != '\0' || std::memchr(id, '\0', 36) != nullptr)
    {
        return false;
    }

    std::string device_id(id, 36);

    for (std::size_t i = 0; i < device_id.size(); ++i) {
        char c = device_id[i];

        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (c != '-') {
                return false;
            }
        }
        else {

            bool hex_digit = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');

            if (!hex_digit) {
                return false;
            }
        }
    }

    if (device_id == self_id) {
        return false;
    }

    const char* name = reinterpret_cast<const char*>(packet + 43);

    const char* name_end = static_cast<const char*>(std::memchr(name, '\0', 64));

    if (name_end == nullptr || name_end == name)
        {
        return false;
    }

    std::string device_name(name, name_end - name);

    for (unsigned char c : device_name) {
        if (c < 32 || c == 127) {
            return false;
        }
    }

    // Decode big-endian port
    std::uint16_t tcp_port = static_cast<std::uint16_t>((static_cast<std::uint16_t>(packet[4]) << 8) |packet[5]);

    if (tcp_port == 0)
        {
        return false;
    }

    char ip_str[INET_ADDRSTRLEN]{};

    if (inet_ntop(AF_INET, &sender_addr.sin_addr,ip_str, sizeof(ip_str)) == nullptr)
        {
        return false;
    }

    peer.device.id = device_id;
    peer.device.name = device_name;
    peer.device.tcp_port = tcp_port;
    peer.ip = ip_str;
    peer.last_seen = std::chrono::steady_clock::now();

    return true;
}

    bool update_peer(PeerDirectory& directory, const Peer& peer)
    {
        //for a single peer

        for (std::size_t i = 0; i < directory.count; ++i) {
            if (directory.peers[i].device.id == peer.device.id) {
                directory.peers[i] = peer;
                return true;
            }
        }

        // Unknown peer: append
        if (directory.count >= maximum_peers) {
            return false;
        }

        directory.peers[directory.count] = peer;
        ++directory.count;

        return true;
    }


    void expire_peers(PeerDirectory& directory, std::chrono::seconds timeout)
    {
        auto current = std::chrono::steady_clock::now();
        std::size_t i = 0;

        while (i < directory.count) {
            auto age = current - directory.peers[i].last_seen;

            if (age >= timeout) {
                directory.peers[i] = directory.peers[directory.count - 1];
                --directory.count;
                directory.peers[directory.count] = Peer{};
            }

            else {
                ++i;
            }
        }
    }

    bool select_peer(const PeerDirectory& directory, Peer& selected)
    {
        PeerDirectory snapshot = directory;

        if (snapshot.count == 0) {
            std::cout << "No available recipients\n";
            return false;
        }

        std::cout << "Available Recipients:\n";

        for (std::size_t i = 0; i < snapshot.count; ++i) {
            const Peer& peer = snapshot.peers[i];

            std::cout << i + 1 << ". "
                      << peer.device.name
                      << " — " << peer.ip
                      << ':' << peer.device.tcp_port
                      << '\n';
        }

        while (true) {
            std::cout << "Select a Recipient (0 to cancel): " << std::flush;

            std::string line;

            if (!std::getline(std::cin, line)) {
                return false;
            }

            std::size_t choice = 0;

            auto result = std::from_chars(
                line.data(),
                line.data() + line.size(),
                choice
            );

            if (result.ec != std::errc{} || result.ptr != line.data() + line.size())
                {
                std::cout << "Enter a number from 0 to " << snapshot.count << "to make a selection\n";
                continue;
                }

            if (choice == 0) {
                return false;
            }

            if (choice > snapshot.count) {
                std::cout << "That number is not listed!\n";
                continue;
            }

            selected = snapshot.peers[choice - 1];
            return true;
        }
    }

    void run_peer_discovery(const DeviceInfo& local_device)
{
    constexpr char multicast_ip[] = "239.255.42.99"; //random
    constexpr std::uint16_t discovery_port = 45455; //random

    constexpr auto announcement_interval = std::chrono::seconds(2);
    constexpr auto peer_timeout = std::chrono::seconds(10);

    if (local_device.tcp_port == 0 || local_device.id.size() != 36 ||
        local_device.name.empty() || local_device.name.size() > 63)
        {
        throw std::invalid_argument("Invalid local device information");
    }

    int discovery_fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (discovery_fd < 0)
    {
        throw std::system_error(errno, std::generic_category(), "discovery socket error");
    }

    struct SocketCleanup {
        int fd;
        ~SocketCleanup()
        {
            close(fd);
        }
    };

    SocketCleanup cleanup{discovery_fd};

    // Allow local instances to share the discovery port.
    int enabled = 1;

    if (setsockopt(discovery_fd, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) < 0)
        {
        throw std::system_error(errno, std::generic_category(), "SO_REUSEADDR error");
    }

#if defined(__APPLE__)
    if (setsockopt(discovery_fd, SOL_SOCKET, SO_REUSEPORT, &enabled, sizeof(enabled)) < 0)
        {
        throw std::system_error(errno, std::generic_category(), "SO_REUSEPORT");
    }
#endif

    // Receive announcements on the shared UDP discovery port.
    sockaddr_in local_address{};
    local_address.sin_family = AF_INET;
    local_address.sin_port = htons(discovery_port);
    local_address.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(discovery_fd,reinterpret_cast<const sockaddr*>(&local_address),sizeof(local_address)) < 0)
        {
        throw std::system_error(errno, std::generic_category(), "bind error");
    }

    ip_mreq membership{};

    if (inet_pton(AF_INET, multicast_ip, &membership.imr_multiaddr) != 1)
    {
        throw std::runtime_error("Invalid multicast address");
    }

    membership.imr_interface.s_addr = htonl(INADDR_ANY);

    if (setsockopt(discovery_fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &membership, sizeof(membership)) < 0)
    {
        throw std::system_error(errno, std::generic_category(), "IP_ADD_MEMBERSHIP error");
    }

    // Limit outgoing multicast to one hop
    unsigned char ttl = 1;

    if (setsockopt(discovery_fd, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof(ttl)) < 0)
    {
        throw std::system_error(errno, std::generic_category(), "IP_MULTICAST_TTL error");
    }

    unsigned char loopback = 1;

    if (setsockopt(discovery_fd, IPPROTO_IP, IP_MULTICAST_LOOP,&loopback, sizeof(loopback)) < 0)
    {
        throw std::system_error(errno, std::generic_category(), "IP_MULTICAST_LOOP error");
    }

    int flags = fcntl(discovery_fd, F_GETFL, 0);

    if (flags < 0) {
        throw std::system_error(errno, std::generic_category(), "fcntl F_GETFL error");
    }

    if (fcntl(discovery_fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        throw std::system_error(errno, std::generic_category(), "fcntl F_SETFL error");
    }

    PeerDirectory directory{};

    auto next_announcement = std::chrono::steady_clock::now();

    std::cout << "Discovering on " << multicast_ip
              << ':' << discovery_port << '\n'
              << "Device: " << local_device.name << '\n'
              << "Press Ctrl+C to stop.\n";

    while (true) {
        auto now = std::chrono::steady_clock::now();

        if (now >= next_announcement) {
            if (!advertise_peer(discovery_fd, multicast_ip, discovery_port, local_device))
            {
                std::cerr << "Could not send announcement (ERROR)\n";
            }

            next_announcement = std::chrono::steady_clock::now() + announcement_interval;
        }

        // Remove peers that have stopped announcing.
        std::size_t previous_count = directory.count;

        expire_peers(directory, peer_timeout);

        if (directory.count < previous_count)
        {
            std::cout << previous_count - directory.count << " peer(s) expired\n";
        }

        now = std::chrono::steady_clock::now();
        int wait_ms = 0;

        if (next_announcement > now) {
            auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(next_announcement - now);

            wait_ms = static_cast<int>(remaining.count()) + 1;
        }

        pollfd watched{};
        watched.fd = discovery_fd;
        watched.events = POLLIN;

        int result = poll(&watched, 1, wait_ms);

        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }

            throw std::system_error(errno, std::generic_category(), "poll error");
        }

        if (result == 0) {
            continue;
        }

        if (watched.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            throw std::runtime_error("Discovery socket error");
        }

        if (watched.revents & POLLIN) {
            Peer incoming{};

            if (receive_peer(discovery_fd, local_device.id, incoming))
            {
                previous_count = directory.count;

                if (!update_peer(directory, incoming))
                {
                    std::cerr << "Peer directory is full\n";
                }
                else if (directory.count > previous_count)
                {
                    std::cout << "Found: "
                              << incoming.device.name
                              << " at " << incoming.ip
                              << ':' << incoming.device.tcp_port
                              << '\n';
                }
            }
        }
    }
}
}