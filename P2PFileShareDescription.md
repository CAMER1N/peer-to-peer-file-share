# Decentralized File-Sharing Application

## Overview

A peer-to-peer file-sharing application that allows users to
discover nearby devices and securely transfer files without
relying on centralized servers or cloud storage.

The initial implementation will focus on local area network
(LAN) communication, with future extensions supporting
internet-based peer-to-peer transfers.

Comparable products: LocalSend, AirDrop, Syncthing.

## Objectives

- Strengthen socket programming and networking fundamentals.
- Design and implement an application-layer protocol.
- Develop proficiency in concurrent systems programming.
- Understand secure communication and peer authentication.
- Explore network performance and transfer optimization.
- Deliver a functional, user-facing desktop application.

## Technology Stack

- Language: C++
- Networking: POSIX sockets
- Device discovery: UDP multicast or mDNS
- Security: OpenSSL
- GUI: Qt
- Build system: CMake
- Testing: Docker, Wireshark, Mininet
- Version control: Git/GitHub


## Development Roadmap

### Phase 1 — Basic File Transfer

Implement a TCP-based client and server capable of
transferring files between two computers.

- [ ] Establish socket connections.
- [ ] Send and receive file metadata.
- [ ] Transfer binary files.
- [ ] Handle partial reads and writes.
- [ ] Verify successful file reconstruction.

### Phase 2 — Peer Discovery

Enable devices to automatically discover one another
without manually entering IP addresses.

- [ ] Implement UDP multicast or mDNS discovery.
- [ ] Advertise device identity and listening port.
- [ ] Maintain a list of available peers.
- [ ] Detect disconnected or unavailable devices.

### Phase 3 — Communication Protocol 

Design a structured application-layer protocol for
coordinating file transfers between peers.

- [ ] Define message types and headers.
- [ ] Implement message serialization and parsing.
- [ ] Handle transfer requests and responses.
- [ ] Validate incoming messages.
- [ ] Implement protocol versioning.

### Phase 4 — Concurrency and Performance

Support simultaneous file transfers while maintaining
efficient resource utilization.

- [ ] Implement concurrent connection handling.
- [ ] Introduce file chunking and buffering.
- [ ] Manage shared state safely.
- [ ] Measure transfer throughput and memory usage.
- [ ] Experiment with different buffer sizes.

### Phase 5 — Transfer Reliability

Improve the application’s ability to handle interruptions
and unexpected failures.

- [ ] Display transfer progress.
- [ ] Implement transfer cancellation.
- [ ] Handle unexpected disconnections.
- [ ] Support interrupted transfer resumption.
- [ ] Verify file integrity using SHA-256.

### Phase 6 — Security

Protect file transfers and establish trust between
communicating devices.

- [ ] Implement encrypted communication using TLS.
- [ ] Implement peer authentication and pairing.
- [ ] Require recipient approval before transferring files.
- [ ] Validate filenames and destination paths.
- [ ] Prevent unauthorized file access.
- [ ] Define a basic threat model.

### Phase 7 — User Interface (Days 13–15)

Develop a desktop interface that makes file sharing
accessible to nontechnical users. I will describe the specific style later.

- [ ] Display discovered devices.
- [ ] Implement file selection and drag-and-drop.
- [ ] Display incoming transfer requests.
- [ ] Show transfer progress and speed.
- [ ] Display transfer history and errors.

### Phase 8 — Testing and Documentation (Days 16–18)

Evaluate the application under different network
conditions and document its architecture.

- [ ] Test across multiple devices.
- [ ] Test malformed protocol messages.
- [ ] Test large files and concurrent transfers.
- [ ] Simulate packet loss and network latency.
- [ ] Benchmark throughput and resource consumption.
- [ ] Write README and design documentation.
- [ ] Record a product demonstration.

## Core Concepts Reinforced

### Networking

- TCP and UDP
- Socket programming
- Multicast and service discovery
- Application-layer protocols
- Network throughput and latency
- Flow control and congestion control

### Operating Systems

- Processes and threads
- Synchronization
- File descriptors
- File I/O
- Memory management and buffering
- Blocking and nonblocking I/O

### Distributed Systems

- Peer-to-peer architectures
- Decentralized discovery
- Failure detection
- Distributed state management
- Recovery from partial failures

### Security

- TLS and encrypted communication
- Peer authentication
- Cryptographic hashing
- Input validation
- Threat modeling
- Secure protocol design

After project is complete:

## Experimental Questions

- How does buffer size affect transfer throughput?
- How does network latency affect transfer performance?
- How efficiently can multiple transfers run concurrently?
- How does encryption affect CPU usage and throughput?
- How does the application recover from network failures?
- How does TCP compare with my previous reliable UDP
  transport implementation?

## Possible Future Extensions

- Internet-based peer-to-peer transfers
- NAT traversal and hole punching
- Folder synchronization
- Multi-peer parallel downloads
- Mobile application support
- Wi-Fi Direct and Bluetooth support
- Distributed file storage
- Bandwidth allocation and prioritization
- Integration with internet-independent messaging

## Resources

- Beej's Guide to Network Programming
  https://beej.us/guide/bgnet/

- LocalSend Protocol Specification
  https://github.com/localsend/protocol

- Syncthing Source Code
  https://github.com/syncthing/syncthing

- OpenSSL Documentation
  https://docs.openssl.org/

- Qt Documentation
  https://doc.qt.io/

- libp2p Documentation
  https://docs.libp2p.io/

## Definition of Completion

A user can launch the application on two computers,
automatically discover the other device, select a file,
approve the transfer, securely transmit the file, and
verify that it arrived intact without requiring an
internet connection or centralized server.


