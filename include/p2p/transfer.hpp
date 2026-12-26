#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <sys/socket.h>  // socket, bind, listen, accept, connect
#include <netinet/in.h>  // sockaddr_in, htons
#include <arpa/inet.h>   // inet_pton
#include <unistd.h>      // close
#include <iostream>     // std::cout
#include <cstdio>       // perror

namespace p2p {


void receive_one_file(std::uint16_t port, const std::filesystem::path& output_directory);
void send_one_file(const std::string& host, std::uint16_t port, const std::filesystem::path& file);
bool send_all_bytes(int fd, const void* data, std::size_t length); //helper for sending a file
bool recv_exact_bytes(int fd, void* buffer, std::size_t length); //helper for receiving a file

}  // namespace p2p
