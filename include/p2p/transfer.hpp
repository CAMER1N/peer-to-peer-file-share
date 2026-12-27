#pragma once

#include <filesystem>
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <system_error>
#include <vector>


#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace p2p {


void listen_and_receive_file(std::uint16_t port, const std::filesystem::path& output_directory);
void connect_and_send_file(const std::string& host, std::uint16_t port, const std::filesystem::path& file);

bool send_all_bytes(int fd, const void* data, std::size_t length); //helper for sending a file
bool recv_exact_bytes(int fd, void* buffer, std::size_t length); //helper for receiving a file

bool send_file_size(int fd, std::uint64_t size); // needed to encode 64 bit file sizes
bool receive_file_size(int fd, std::uint64_t& size); // htobe64() and be64toh() through <endian.h> are possible alternatives

bool validate_filename(const std::string& filename);

bool send_file_on_socket(int fd, const std::filesystem::path& file);
bool receive_file_on_socket( int fd, const std::filesystem::path& output_directory);



}  // namespace p2p
