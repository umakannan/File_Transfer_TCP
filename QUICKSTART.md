# Quick Start Guide

## Build the Project

```bash
mkdir build && cd build
cmake ..
make
```

## Run a Simple Test

### Terminal 1 (Server):
```bash
cd build
./ft_server 8080
```

### Terminal 2 (Client):
```bash
cd build
./ft_client 127.0.0.1 8080 ../README.md
```

## What Happens

1. Server starts listening on port 8080
2. Client connects and initiates handshake
3. Client sends file metadata (name, size, checksum)
4. Client transfers file in 64 KB chunks
5. Server acknowledges each chunk
6. Server verifies checksum after transfer
7. Transfer completes or reports errors

## Expected Output

**Server:**
```
Server listening on port 8080
Client connected from 127.0.0.1
Handshake successful
Receiving file: README.md
Size: 2456 bytes
Expected checksum: abc123...
Progress: 100%
Actual checksum: abc123...
Checksum verified successfully!
File transfer completed successfully: README.md
```

**Client:**
```
Calculating checksum...
Checksum: abc123...
Connecting to 127.0.0.1:8080...
Connected successfully
Handshake successful
Metadata sent
Transferring file: README.md (2456 bytes)
Progress: 100%
File transfer completed successfully!
```

## Testing Large Files

Create a 1 GB test file:
```bash
dd if=/dev/urandom of=testfile.dat bs=1M count=1024
```

Transfer it:
```bash
# Terminal 1
./ft_server 9000

# Terminal 2
./ft_client 127.0.0.1 9000 testfile.dat
```

## Run Unit Tests

```bash
cd build
ctest
```

Or run individually:
```bash
./tests/test_checksum
./tests/test_file_handler
./tests/test_protocol
```

## Troubleshooting

**Connection refused:**
- Ensure server is running before starting client
- Check firewall settings
- Verify port is not in use

**Checksum mismatch:**
- Network corruption occurred
- File was modified during transfer
- Check disk integrity

**Build errors:**
- Install OpenSSL: `sudo apt-get install libssl-dev`
- Ensure CMake 3.10+ is installed
- Use C++17 compatible compiler

## Performance Tips

For maximum throughput on fast networks:
- Use wired connection instead of WiFi
- Increase TCP buffer sizes (OS level)
- Test on local network first
- Monitor with `iftop` or `nethogs`

## Network Transfer Example

Between two machines on the same network:

**Machine A (192.168.1.100):**
```bash
./ft_server 8080
```

**Machine B:**
```bash
./ft_client 192.168.1.100 8080 largefile.iso
```
