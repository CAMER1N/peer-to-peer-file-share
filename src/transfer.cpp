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


void listen_and_receive_file(std::uint16_t port, const std::filesystem::path& output_directory) {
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

    bool success = receive_file_on_socket(peer_fd, output_directory);

    close(peer_fd);
    close(receiver_fd);

    if (success)
    {
        std::cout << "File saved and completion confirmed\n";
    }
    else
    {
        std::cerr << "Transfer declined OR did not finish normally\n";
    }

}

void connect_and_send_file(const std::string& host, std::uint16_t port, const std::filesystem::path& file)

{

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

    bool success = send_file_on_socket(sender_fd, file);

    close(sender_fd);

    if (success)
    {
        std::cout << "Receiver confirmed; The file was saved\n";
    }
    else
    {
        std::cerr << "Transfer did not finish with confirmation\n";
    }
}

bool send_file_size(int fd, std::uint64_t size)
{
    unsigned char bytes[8]{};

    for (std::size_t i = 0; i < sizeof(bytes); ++i) {
        bytes[7 - i] = static_cast<unsigned char>(size & 0xff);
        size >>= 8;
    }

    return send_all_bytes(fd, bytes, sizeof(bytes));
}

bool receive_file_size(int fd, std::uint64_t& size)

{
    unsigned char bytes[8]{};

    if (!recv_exact_bytes(fd, bytes, sizeof(bytes))) {
        return false;
    }

    size = 0;

    for (unsigned char byte : bytes) {
        size = (size << 8) | byte;
    }

    return true;
}

bool validate_filename(const std::string& filename)
{
    //denying directory entries (for now)

    if (filename.empty() || filename.size() > 255 || filename == "." || filename == "..") {
        return false;
     }

    for (unsigned char c : filename) {
        if (c == '/' || c == '\\' || c < 32 || c == 127) {
            return false;
        }
    }

    return true;
}


bool send_file_on_socket(int fd, const std::filesystem::path& file)
{
    std::error_code error;

    if (!std::filesystem::is_regular_file(file, error) || error) {
        std::cerr << "Must be a standard system file\n";
        return false;
    }

    std::ifstream input(file, std::ios::binary);

    if (!input) {
        std::cerr << "Cannot open source file\n";
        return false;
    }

    std::uintmax_t measured_size = std::filesystem::file_size(file, error);

    if (error || measured_size > std::numeric_limits<std::uint64_t>::max())
    {
        std::cerr << "Cannot determine a file size\n";
        return false;
    }

    auto file_size = static_cast<std::uint64_t>(measured_size);

    // Send only the basename, not the full local path
    std::string filename = file.filename().string();

    if (!validate_filename(filename)) {
        std::cerr << "Unsupported filename\n";
        return false;
    }

    // field 1: filename length
    std::uint32_t network_length = htonl(static_cast<std::uint32_t>(filename.size()));

    if (!send_all_bytes(fd, &network_length, sizeof(network_length)))
    {
        return false;
    }

    // field 2: filename bytes
    if (!send_all_bytes(fd, filename.data(), filename.size()))
    {
        return false;
    }

    // field 3: file (payload) size
    if (!send_file_size(fd, file_size))
    {
        return false;
    }

    unsigned char accepted{};

    if (!recv_exact_bytes(fd, &accepted, sizeof(accepted)))
    {
        std::cerr << "Could not receive acceptance response\n";
        return false;
    }

    if (accepted != 1)
    {
        std::cerr << "Transfer not accepted\n";
        return false;
    }

    // streaming the contents in chunks
    char buffer[64 * 1024];
    std::uint64_t remaining = file_size;

    while (remaining > 0)
    {
        std::size_t chunk_size = std::min<std::uint64_t>(remaining, sizeof(buffer));

        input.read(buffer, static_cast<std::streamsize>(chunk_size));

        if (input.gcount() != static_cast<std::streamsize>(chunk_size))
        {
            std::cerr << "Source read failed (size count failure)\n";
            return false;
        }

        if (!send_all_bytes(fd, buffer, chunk_size))
        {
            return false;
        }

        remaining -= chunk_size;
    }

    unsigned char completed{};

    if (!recv_exact_bytes(fd, &completed, sizeof(completed)))
    {
        std::cerr << "Completion confirmation unavailable, check receiver for save\n";
        return false;
    }

    if (completed != 1)
    {
        std::cerr << "Receiver could not save the file\n";
        return false;
    }

    return true;
}





bool receive_file_on_socket(int fd, const std::filesystem::path& output_directory)
{
    // field 1: filename length
    std::uint32_t network_length{};

    if (!recv_exact_bytes(fd, &network_length, sizeof(network_length)))
    {
        return false;
    }

    std::uint32_t filename_length = ntohl(network_length);

    if (filename_length == 0 || filename_length > 255)
    {
        std::cerr << "Invalid filename length\n";
        return false;
    }

    // field 2: filename bytes
    std::string filename(filename_length, '\0');

    if (!recv_exact_bytes(fd, filename.data(), filename.size()))
    {
        return false;
    }

    if (!validate_filename(filename))
    {
        std::cerr << "Unable to validate filename\n";
        return false;
    }

    // field 3: file size
    std::uint64_t file_size{};

    if (!receive_file_size(fd, file_size))
    {
        return false;
    }

    // chosen application limit
    constexpr std::uint64_t maximum_file_size = 10ULL * 1024 * 1024 * 1024; // 10 GiB

    if (file_size > maximum_file_size)
    {
        std::cerr << "File exceeds the size limit (~10 GB)\n";
        return false;
    }

    std::cout << "Incoming: " << filename << " (" << file_size << " bytes)\n\n" << "Accept? [y/N] " << std::flush;

    std::string answer;
    std::getline(std::cin, answer);

    if (answer != "y" && answer != "Y")
    {
        unsigned char rejected = 0;
        send_all_bytes(fd, &rejected, sizeof(rejected));
        return false;
    }

    std::error_code error;
    std::filesystem::create_directories(output_directory, error);

    if (error)
    {
        std::cerr << "Cannot create destination directory\n";
        return false;
    }

    std::filesystem::path destination = output_directory / filename; //friend / operator

    // Create a new temp file
    std::string pattern = (output_directory / ".p2p-XXXXXX").string();
    std::vector<char> temporary_name(pattern.begin(), pattern.end());
    temporary_name.push_back('\0');

    int temporary_fd = mkstemp(temporary_name.data());

    if (temporary_fd < 0)
    {
        perror("mkstemp failed");
        return false;
    }

    std::FILE* output = fdopen(temporary_fd, "wb");

    if (!output) {
        close(temporary_fd);
        unlink(temporary_name.data());
        return false;
    }

    // set up is complete
    unsigned char accepted = 1;
    bool success = send_all_bytes(fd, &accepted, sizeof(accepted));

    char buffer[64 * 1024];
    std::uint64_t remaining = file_size;

    while (success && remaining > 0)
        {

        std::size_t chunk_size = static_cast<std::size_t>(std::min<std::uint64_t>(remaining, sizeof(buffer)));

        if (!recv_exact_bytes(fd, buffer, chunk_size))
        {
            success = false;
            break;
        }

        if (std::fwrite(buffer, 1, chunk_size, output) != chunk_size)
        {
            success = false;
            break;
        }

        remaining -= chunk_size;
    }

    if (std::fclose(output) != 0) {
        success = false;
    }

    if (success)
    {
        if (link(temporary_name.data(), destination.c_str()) != 0)
        {
            perror("Cannot publish received file");
            success = false;
        }
    }

    if (unlink(temporary_name.data()) != 0)
    {
        perror("Cannot remove temp file");
    }

    if (!success)
    {
        return false;
    }

    unsigned char completed = 1;

    if (!send_all_bytes(fd, &completed, sizeof(completed)))
    {
        std::cerr << "completion response failed, check if file is saved\n";
        return false;
    }

    return true;
}


}  // namespace p2p
