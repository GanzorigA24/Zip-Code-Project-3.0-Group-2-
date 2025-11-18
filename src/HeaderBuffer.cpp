/**
 * @file HeaderBuffer.cpp
 * @brief Implementation of HeaderBuffer for reading and writing header records
 *        in length-indicated and blocked sequence set files.
 */
#include "HeaderBuffer.h"
#include "HeaderRecord.h"
#include <fstream>
#include <vector>
#include <cstring>

/**
 * @brief Default constructor. Initializes error flags.
 */
HeaderBuffer::HeaderBuffer() : errorState(false), lastError("") {}

/**
 * @brief Destructor.
 */
HeaderBuffer::~HeaderBuffer()
{
    // Destructor
}

/**
 * @brief Reads the header record from a file.
 *
 * The header format contains a fixed-size prefix (first 10 bytes) which includes:
 *  - file type
 *  - version
 *  - headerSize (at byte offset 6)
 *
 * After reading the prefix, the full header is read using the indicated size,
 * and then passed into HeaderRecord::deserialize().
 *
 * @param filename Path to the file containing a header record.
 * @param header Output parameter: populated HeaderRecord object.
 * @return true if header successfully read and parsed; false otherwise.
 */
bool HeaderBuffer::readHeader(const std::string& filename, HeaderRecord& header)
{
     std::ifstream file(filename, std::ios::binary);
    if (!file.is_open())
    {
        setError("Cannot open file: " + filename);
        std::cerr << getLastError() << std::endl;
        return false;
    }

    // Read enough bytes to get to headerSize field
    constexpr size_t MIN_HEADER_READ = 10;
    std::vector<uint8_t> buffer(MIN_HEADER_READ);

    file.read(reinterpret_cast<char*>(buffer.data()), MIN_HEADER_READ);
    if (file.gcount() < MIN_HEADER_READ) 
    {
        setError("File too small to contain a valid header");
        std::cerr << getLastError() << std::endl;
        return false;
    }

    // Extract headerSize
    uint32_t headerSize = 0;
    std::memcpy(&headerSize, buffer.data() + 6, sizeof(headerSize));

    // Read full header based on headerSize 
    buffer.resize(headerSize);
    file.seekg(0, std::ios::beg);
    file.read(reinterpret_cast<char*>(buffer.data()), headerSize);
    if (file.gcount() < static_cast<std::streamsize>(headerSize)) 
    {
        setError("Header incomplete");
        std::cerr << getLastError() << std::endl;
        return false;
    }

    file.close();

    // Deserialize header
    header = HeaderRecord::deserialize(buffer.data());
    return true;
}
/**
 * @brief Writes a header record to a new binary file.
 *
 * Overwrites the file if it already exists.
 *
 * @param filename The destination file path.
 * @param header HeaderRecord object containing the metadata to write.
 * @return true if successfully written; false otherwise.
 */
bool HeaderBuffer::writeHeader(const std::string& filename, const HeaderRecord& header)
{
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) 
    {
        setError("Cannot create file: " + filename);
        return false;
    }
    
    auto headerData = header.serialize();
    file.write(reinterpret_cast<char*>(headerData.data()), headerData.size());
    file.close();
    
    return true;
}
/**
 * @brief Returns whether an error occurred.
 * @return true if an error has been recorded.
 */
bool HeaderBuffer::hasError() const 
{
    return errorState;
}
/**
 * @brief Gets the last error message.
 * @return The stored descriptive error message.
 */
std::string HeaderBuffer::getLastError() const 
{
    return lastError;
}
/**
 * @brief Sets internal error state and message.
 * @param message Text describing the error.
 */
void HeaderBuffer::setError(const std::string& message) 
{
    errorState = true;
    lastError = message;
}