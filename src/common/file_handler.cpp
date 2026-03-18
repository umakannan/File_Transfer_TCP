#include "file_handler.h"
#include <sys/stat.h>

FileHandler::FileHandler() : fileSize(0), readMode(false) {}

FileHandler::~FileHandler() {
    close();
}

bool FileHandler::openForRead(const std::string& path) {
    filepath = path;
    readMode = true;
    
    file.open(filepath, std::ios::binary | std::ios::in);
    if (!file.is_open()) {
        errorMsg = "Failed to open file for reading: " + filepath;
        return false;
    }
    
    file.seekg(0, std::ios::end);
    fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    return true;
}

bool FileHandler::openForWrite(const std::string& path) {
    filepath = path;
    readMode = false;
    
    file.open(filepath, std::ios::binary | std::ios::out | std::ios::trunc);
    if (!file.is_open()) {
        errorMsg = "Failed to open file for writing: " + filepath;
        return false;
    }
    
    fileSize = 0;
    return true;
}

uint64_t FileHandler::getFileSize() {
    return fileSize;
}

std::string FileHandler::getFileName() {
    size_t pos = filepath.find_last_of("/\\");
    if (pos != std::string::npos) {
        return filepath.substr(pos + 1);
    }
    return filepath;
}

bool FileHandler::readChunk(std::vector<uint8_t>& buffer, size_t chunkSize) {
    if (!file.is_open() || !readMode) {
        errorMsg = "File not open for reading";
        return false;
    }
    
    buffer.resize(chunkSize);
    file.read(reinterpret_cast<char*>(buffer.data()), chunkSize);
    
    std::streamsize bytesRead = file.gcount();
    if (bytesRead > 0) {
        buffer.resize(bytesRead);
        return true;
    }
    
    buffer.clear();
    return false;
}

bool FileHandler::writeChunk(const std::vector<uint8_t>& buffer) {
    if (!file.is_open() || readMode) {
        errorMsg = "File not open for writing";
        return false;
    }
    
    file.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
    if (file.fail()) {
        errorMsg = "Failed to write chunk";
        return false;
    }
    
    fileSize += buffer.size();
    return true;
}

void FileHandler::close() {
    if (file.is_open()) {
        file.close();
    }
}

bool FileHandler::isOpen() const {
    return file.is_open();
}

bool FileHandler::isEOF() const {
    return file.eof();
}

std::string FileHandler::getError() const {
    return errorMsg;
}
