# File Transfer Utility

A cross-platform TCP-based file transfer utility that securely transfers files over the network with integrity verification.

## Features

- Supports large files up to 16 GB
- SHA-256 checksum verification for integrity
- Chunked transfer with acknowledgements
- Cross-platform (Linux, macOS, Windows)
- Error handling and reporting
- Progress tracking
- Bandwidth optimization through configurable chunk sizes

## Requirements

- CMake 3.10 or higher
- C++17 compatible compiler (GCC, Clang, MSVC)
- OpenSSL library (for SHA-256 checksums)

### Installing OpenSSL

**Ubuntu/Debian:**
```bash
sudo apt-get install libssl-dev
```

**macOS:**
```bash
brew install openssl
```

**Windows:**
Download and install from https://slproweb.com/products/Win32OpenSSL.html

## Building

### Linux/macOS

```bash
mkdir build
cd build
cmake ..
make
```

### Windows

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

## Running

### Start the server

```bash
./ft_server [port]
```

Default port is 8080 if not specified.

Example:
```bash
./ft_server 8080
```

### Send a file from client

```bash
./ft_client <server_ip> <port> <filepath>
```

Example:
```bash
./ft_client 192.168.1.100 8080 /path/to/file.dat
```

## Running Tests

```bash
cd build
ctest
```

Or run individual tests:
```bash
./tests/test_checksum
./tests/test_file_handler
./tests/test_protocol
```

## Cleaning

```bash
cd build
make clean
```

Or to completely remove build artifacts:
```bash
rm -rf build
```

## Usage Example

Transfer a large file between two machines:

**On the receiving machine:**
```bash
./ft_server 8080
```

**On the sending machine:**
```bash
./ft_client 192.168.1.100 8080 largefile.iso
```

The server will receive the file and verify its integrity using SHA-256 checksum.

## Protocol Details

The utility uses a custom TCP protocol with the following message types:

- HANDSHAKE: Initial connection establishment
- METADATA: File information (name, size, checksum, chunk size)
- DATA_CHUNK: File data in chunks
- ACK: Acknowledgement for received chunks
- ERROR: Error reporting
- COMPLETE: Transfer completion signal

Each message includes a type byte, payload size, and payload data.

## Architecture

The project is structured into modular components:

- **network**: Cross-platform socket abstraction
- **protocol**: Message serialization/deserialization
- **checksum**: SHA-256 integrity verification
- **file_handler**: Chunked file I/O operations
- **server**: Receives files
- **client**: Sends files

See ARCHITECTURE.md for detailed design documentation.

## Handling Large Files (16 GB and Beyond)

This project is designed to handle large files, including those exceeding 16 GB, with the following mechanisms:

1. **Chunk-Based Processing**:
   - Files are processed in smaller chunks, ensuring that memory usage remains low regardless of file size.
   - The `readChunk` and `writeChunk` methods in the `FileHandler` class handle data incrementally.

2. **64-Bit File Offsets**:
   - The project uses `std::fstream`, which supports 64-bit file offsets on modern systems, allowing seamless handling of large files.

3. **Protocol Design**:
   - The file transfer protocol supports metadata fields (e.g., `filesize`) that use 64-bit integers, ensuring compatibility with large file sizes.

4. **Filesystem and OS Support**:
   - The utility relies on the underlying filesystem and operating system to support large files. Ensure that the filesystem (e.g., NTFS, ext4) is configured to handle files larger than 16 GB.

5. **Testing**:
   - The implementation has been tested with large files to verify performance and correctness.
