# Roadmap

## Agreed scope

- POSIX systems: begin on the developer's own OS, then verify macOS/Linux portability.
- Same LAN or hotspot; no internet, cloud account, or central server required.
- C++17, POSIX sockets, CMake; OpenSSL for established TLS functionality later.
- CLI first, Qt later; keep the transfer engine independent of the interface.
- Learning through scaffolding and small implementation exercises.
- Explicit acceptance for every transfer, with no repeated prompt per chunk.
- Milestones have completion criteria, not deadlines.

## 1. Manual connection and a single-file transfer

Start on loopback with two terminal processes. Add a minimal framed protocol
before transferring any file: version, message type, bounded payload length,
filename, and 64-bit file size with an explicit byte order. Document the exact
wire layout before implementing serialization. Do not send raw C++ structs.
Choose explicit filename and file-size limits and reject out-of-range values.

Use blocking TCP, one connection, and one file. Implement exact-read/write helpers,
RAII socket ownership, bounded buffering, accept/reject responses, and a final
completion response. Sender waits for acceptance before sending file contents.
Use temporary output files, restrict received names to safe basenames, and never
overwrite an existing destination. Define disconnect and incomplete-file behavior.
Set bounded connection/metadata timeouts so an idle peer cannot hang setup forever.

Done when empty, text, and binary files arrive byte for byte on loopback, rejection
sends no file body, and interrupted transfers never appear as completed files.
This is an unencrypted learning milestone; LAN deployment follows milestone 3.

## 2. Protocol and failure handling

Extract framing/parsing from transport operations. Specify supported versions,
message ordering, error responses, cancellation, limits, and state transitions.
Handle malformed messages, premature EOF, excess lengths, slow peers, disk errors,
and destination collisions. Add meaningful tests for parsing and transfer failures.

Done when malformed or truncated input produces a bounded, clean failure and
the user can tell whether a transfer completed, was rejected, or failed.

## 3. Secure, approved transfers on the LAN

Define the threat model and device identity before exposing the listener to the
LAN. Integrate TLS through OpenSSL, persistent device identity, and an explicit
first-use verification/pairing flow. Use established certificate verification
or pinning mechanisms; never treat encryption alone as proof of peer identity.
Make identity changes visible and require re-verification. Store private keys with
appropriate local file permissions. Add SHA-256 verification using library APIs;
a standalone digest does not authenticate the sender.

Normal incoming request: one prompt showing the device, verification status,
filename, size, and destination, with Accept/Decline. Identity verification adds
friction on first pairing or an identity change, not on every ordinary transfer.
An advertised device name is only a label. Acceptance remains required even for
previously paired devices. No account or per-transfer password is planned.

Done when two machines can transfer securely by manually supplied LAN address,
unverified identities are handled explicitly, and rejection prevents file delivery.

## 4. Automatic peer discovery

Choose UDP multicast or mDNS at this milestone. Advertise only the information
needed to find a peer and its listening port. Track last-seen times and expire
stale peers. Treat discovery announcements as untrusted; authenticate on connection.
Retain manual address entry for networks where multicast is unavailable.

Done when two LAN peers discover each other and transfers still work through
manual entry if discovery is blocked.

## 5. Progress, cancellation, and concurrency

Expose engine events for progress, speed, acceptance, completion, and errors.
Add cancellation and bounded simultaneous transfers. Keep blocking work off the
eventual UI thread and bound queue sizes, open files, threads, and memory use.
Measure throughput before choosing optimizations. TCP already supplies reliable,
ordered bytes; application framing defines message boundaries.

Done when multiple transfers have independent progress and cancellation, and an
idle or failed connection does not stall the entire application.

## 6. Interrupted-transfer resume

Define persistent partial-transfer state, file identification, offset validation,
source-change detection, and cleanup. Resume only with the correct peer and user
authorization. Verify the completed file before publishing it. This milestone can
follow Qt if a usable interface becomes the higher priority.

Done when a disconnected transfer can resume safely and changed source files or
mismatched partial files are rejected.

## 7. Qt desktop interface

Agree on visual style later. Connect the engine to a device list, file picker,
drag-and-drop, a single acceptance dialog, progress, cancellation, and history.
Keep GUI widgets out of the transfer engine.

Done when a nontechnical user can launch two instances on separate machines and
complete an approved, secure transfer without entering an IP address.

## 8. Validation and documentation

Validate at each milestone; use this final stage for the broader matrix: macOS
and Linux, real LAN devices, large files, concurrent transfers, disk failures,
connection loss, and latency/loss experiments. Use Docker where useful for Linux
isolation, Wireshark for observing traffic, and Mininet optionally for controlled
network experiments. Document setup, protocol, architecture, trust model, known
limits, and benchmark methodology. Record a demonstration.

## Deferred scope

Internet transfers, NAT traversal, Wi-Fi Direct, Bluetooth, mobile clients,
folder synchronization, distributed storage, and multi-peer downloads.
