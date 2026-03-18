#include <iostream>
#include <cassert>
#include <vector>
#include <fstream>
#include "../include/file_handler.h"

void testOpenForRead() {
    const char* testFile = "test_read_file.txt";
    
    std::ofstream file(testFile);
    file << "Test data for reading";
    file.close();
    
    FileHandler handler;
    bool result = handler.openForRead(testFile);
    
    assert(result == true);
    assert(handler.isOpen() == true);
    assert(handler.getFileSize() > 0);
    
    handler.close();
    remove(testFile);
    
    std::cout << "Open for read test passed" << std::endl;
}

void testOpenForWrite() {
    const char* testFile = "test_write_file.txt";
    
    FileHandler handler;
    bool result = handler.openForWrite(testFile);
    
    assert(result == true);
    assert(handler.isOpen() == true);
    
    handler.close();
    remove(testFile);
    
    std::cout << "Open for write test passed" << std::endl;
}

void testReadChunk() {
    const char* testFile = "test_chunk_read.txt";
    
    std::ofstream file(testFile);
    file << "0123456789ABCDEFGHIJ";
    file.close();
    
    FileHandler handler;
    handler.openForRead(testFile);
    
    std::vector<uint8_t> buffer;
    bool result = handler.readChunk(buffer, 10);
    
    assert(result == true);
    assert(buffer.size() == 10);
    assert(buffer[0] == '0');
    assert(buffer[9] == '9');
    
    handler.close();
    remove(testFile);
    
    std::cout << "Read chunk test passed" << std::endl;
}

void testWriteChunk() {
    const char* testFile = "test_chunk_write.txt";
    
    FileHandler handler;
    handler.openForWrite(testFile);
    
    std::vector<uint8_t> data = {'H', 'e', 'l', 'l', 'o'};
    bool result = handler.writeChunk(data);
    
    assert(result == true);
    
    handler.close();
    
    std::ifstream file(testFile);
    std::string content;
    std::getline(file, content);
    file.close();
    
    assert(content == "Hello");
    
    remove(testFile);
    
    std::cout << "Write chunk test passed" << std::endl;
}

void testMultipleChunks() {
    const char* testFile = "test_multiple_chunks.txt";
    
    FileHandler writeHandler;
    writeHandler.openForWrite(testFile);
    
    for (int i = 0; i < 5; ++i) {
        std::vector<uint8_t> data = {'A' + i};
        writeHandler.writeChunk(data);
    }
    writeHandler.close();
    
    FileHandler readHandler;
    readHandler.openForRead(testFile);
    
    for (int i = 0; i < 5; ++i) {
        std::vector<uint8_t> buffer;
        readHandler.readChunk(buffer, 1);
        assert(buffer.size() == 1);
        assert(buffer[0] == 'A' + i);
    }
    readHandler.close();
    
    remove(testFile);
    
    std::cout << "Multiple chunks test passed" << std::endl;
}

int main() {
    std::cout << "Running file handler tests..." << std::endl;
    
    testOpenForRead();
    testOpenForWrite();
    testReadChunk();
    testWriteChunk();
    testMultipleChunks();
    
    std::cout << "All file handler tests passed!" << std::endl;
    return 0;
}
