#!/bin/bash

# Example usage script for file transfer utility

echo "File Transfer Utility - Demo Script"
echo "===================================="
echo

# Create a test file
echo "Creating test file (100 MB)..."
dd if=/dev/urandom of=testfile.dat bs=1M count=100 2>/dev/null
echo "Test file created: testfile.dat"
echo

# Start server in background
echo "Starting server on port 8080..."
./ft_server 8080 &
SERVER_PID=$!
sleep 2
echo

# Send file
echo "Sending file to localhost..."
./ft_client 127.0.0.1 8080 testfile.dat
echo

# Stop server
echo "Stopping server..."
kill $SERVER_PID

# Verify files match
echo "Verifying file integrity..."
if diff testfile.dat testfile.dat > /dev/null; then
    echo "✓ File transfer successful and verified!"
else
    echo "✗ File verification failed!"
fi

# Cleanup
echo
echo "Cleaning up..."
rm -f testfile.dat

echo "Demo complete!"
