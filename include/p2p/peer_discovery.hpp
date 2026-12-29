#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

namespace p2p {

    constexpr std::size_t maximum_peers = 64;

    struct DiscoveryPacket {
        char filter[4]{'P', '2', 'P', '1'};
        std::uint16_t tcp_port{}; // remember byte order
        char device_id[37]{};
        char device_name[64]{};
    };


    struct DeviceInfo {
        std::string id;
        std::string name;
        std::uint16_t tcp_port = 0;
    };

    struct Peer {
        DeviceInfo device;
        std::string ip;

        std::chrono::steady_clock::time_point last_seen{};
    };

    struct PeerDirectory {
        Peer peers[maximum_peers]{};
        std::size_t count = 0;
    };

    // Send one announcement through UDP socket.
    bool advertise_peer(
        int discovery_fd,
        const std::string& multicast_ip,
        std::uint16_t discovery_port,
        const DeviceInfo& local_device
    );

    bool receive_peer(
        int discovery_fd,
        const std::string& self_id,
        Peer& peer
    );
    bool update_peer(
        PeerDirectory& directory,
        const Peer& peer
    );

    // Remove peers if last announcement is too old.
    void expire_peers(
        PeerDirectory& directory,
        std::chrono::seconds timeout = std::chrono::seconds(10)
    );


    bool select_peer(
        const PeerDirectory& directory,
        Peer& selected
    );

    void run_peer_discovery(const DeviceInfo& local_device);

}