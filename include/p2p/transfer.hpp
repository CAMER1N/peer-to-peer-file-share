#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace p2p {

// Milestone 1: one file, one connection, blocking I/O, loopback only.
// These functions currently throw: implement the exercises in README.md.
void receive_one(std::uint16_t port, const std::filesystem::path& output_directory);
void send_one(const std::string& host, std::uint16_t port,
              const std::filesystem::path& file);

}  // namespace p2p
