#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <string>
#include <cstdint>
#include <fstream>
#include <vector>

class FileHandler {
public:
    FileHandler();
    ~FileHandler();
    
    bool openForRead(const std::string& filepath);
    bool openForWrite(const std::string& filepath);
    
    uint64_t getFileSize();
    std::string getFileName();
    
    bool readChunk(std::vector<uint8_t>& buffer, size_t chunkSize);
    bool writeChunk(const std::vector<uint8_t>& buffer);
    
    void close();
    bool isOpen() const;
    bool isEOF() const;
    
    std::string getError() const;

private:
    std::fstream file;
    std::string filepath;
    std::string errorMsg;
    uint64_t fileSize;
    bool readMode;
};

#endif
