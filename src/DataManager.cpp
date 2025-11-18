/**
 * @file DataManager.cpp
 * @brief Implements state-level geographic extreme calculations for ZipCodeRecord data.
 */
// DataManager.cpp
#include "DataManager.h"
#include "ZipCodeRecord.h"
#include <sstream>
#include <map>
#include <iostream>

/**
 * @brief Updates the extreme ZIP code records (east/west/north/south) for a state.
 * @param ex Reference to the Extremes structure to update.
 * @param rec The current ZipCodeRecord being processed.
 */
void DataManager::updateExtremes(Extremes& ex, const ZipCodeRecord& rec) 
{
    if (!ex.initialized) 
    {
        ex.easternmost = rec;
        ex.westernmost = rec;
        ex.northernmost = rec;
        ex.southernmost = rec;
        ex.initialized = true;
        return;
    }
    if (rec.isEastOf(ex.easternmost))   ex.easternmost = rec;
    if (rec.isWestOf(ex.westernmost))   ex.westernmost = rec;
    if (rec.isNorthOf(ex.northernmost)) ex.northernmost = rec;
    if (rec.isSouthOf(ex.southernmost)) ex.southernmost = rec;
}
/**
 * @brief Processes a single ZipCodeRecord and updates the state’s extremes.
 * @param rec The record to process.
 */
void DataManager::processRecord(const ZipCodeRecord& rec) 
{
    const char* st = rec.getState();
    if (!st || st[0] == '\0') return;
    
    // Enforce two-char state IDs
    if (st[0] == '\0' || st[1] == '\0' || st[2] != '\0') return;
    
    Extremes& ex = stateExtremes_[std::string(st)];
    updateExtremes(ex, rec);
}
/**
 * @brief Reads and processes all records from a CSV file.
 * @param csvPath Path to the CSV file.
 * @return Number of processed records.
 * @throws std::runtime_error if no valid records processed.
 */
std::size_t DataManager::processFromCsv(const std::string& csvPath) 
{
    stateExtremes_.clear();
    
    CSVBuffer buf;
    if (!buf.openFile(csvPath)) 
    {
        std::ostringstream oss;
        oss << "Failed to open CSV \"" << csvPath << "\"";
        if (buf.hasError()) oss << " - " << buf.getLastError();
        throw std::runtime_error(oss.str());
    }
    
    std::size_t processed = 0;
    ZipCodeRecord rec;
    
    // Stream through records
    while (buf.hasMoreRecords()) 
    {
        if (buf.getNextRecord(rec)) 
        {
            processRecord(rec);
            ++processed;
        } 
        else if (buf.hasError()) 
        {
            std::cerr << "Parse error on line " << buf.getCurrentLineNumber()
                      << ": " << buf.getLastError() << "\n";
        }
    }
    
    buf.closeFile();
    
    if (processed == 0) 
    {
        throw std::runtime_error("No valid records processed from: " + csvPath);
    }
    return processed;
}
/**
 * @brief Reads length-indicated (.zcd) file format and processes ZIP records.
 * @param zcdPath Path to the .zcd file.
 * @return Number of processed records.
 * @throws std::runtime_error if header or data cannot be processed.
 */
std::size_t DataManager::processFromLengthIndicated(const std::string& zcdPath) 
{
    stateExtremes_.clear();
    
    // Read header first
    HeaderBuffer headerBuf;
    HeaderRecord header;
    if (!headerBuf.readHeader(zcdPath, header)) {
        std::ostringstream oss;
        oss << "Failed to read header from \"" << zcdPath << "\"";
        if (headerBuf.hasError()) oss << " - " << headerBuf.getLastError();
        throw std::runtime_error(oss.str());
    }
    
    // Open data buffer
    CSVBuffer buf;
    if (!buf.openLengthIndicatedFile(zcdPath, header.getHeaderSize())) 
    {
        std::ostringstream oss;
        oss << "Failed to open length-indicated file \"" << zcdPath << "\"";
        if (buf.hasError()) oss << " - " << buf.getLastError();
        throw std::runtime_error(oss.str());
    }
    
    std::size_t processed = 0;
    ZipCodeRecord rec;
    
    // Stream through records
    while (buf.getNextLengthIndicatedRecord(rec)) 
    {
        processRecord(rec);
        ++processed;
    }
    
    buf.closeFile();
    
    if (processed == 0) 
    {
        throw std::runtime_error("No valid records processed from: " + zcdPath);
    }
    return processed;
}
/**
 * @brief Prints a summary table of statewide geographic extremes.
 * @param os Output stream to print to.
 */
void DataManager::printTable(std::ostream& os) const 
{
    os << "State, EasternmostZIP, WesternmostZIP, NorthernmostZIP, SouthernmostZIP\n";
    
    std::map<std::string, Extremes> sorted(stateExtremes_.begin(), stateExtremes_.end());
    for (const auto& kv : sorted) {
        const std::string& state = kv.first;
        const Extremes& ex = kv.second;
        if (!ex.initialized) continue;
        
        os << state << ", "
           << ex.easternmost.getZipCode()  << ", "
           << ex.westernmost.getZipCode()  << ", "
           << ex.northernmost.getZipCode() << ", "
           << ex.southernmost.getZipCode() << "\n";
    }
}
/**
 * @brief Generates a deterministic signature string for verifying dataset equivalence.
 * @return A multi-line signature string.
 */
std::string DataManager::signature() const 
{
    std::ostringstream oss;
    std::map<std::string, Extremes> sorted(stateExtremes_.begin(), stateExtremes_.end());
    for (const auto& kv : sorted) 
    {
        const std::string& state = kv.first;
        const Extremes& ex = kv.second;
        if (!ex.initialized) continue;
        oss << state << ":"
            << ex.easternmost.getZipCode()  << "|"
            << ex.westernmost.getZipCode()  << "|"
            << ex.northernmost.getZipCode() << "|"
            << ex.southernmost.getZipCode() << "\n";
    }
    return oss.str();
}
/**
 * @brief Convenience method: generate signature directly from CSV.
 */
std::string DataManager::signatureFromCsv(const std::string& csvPath) 
{
    DataManager mgr;
    mgr.processFromCsv(csvPath);
    return mgr.signature();
}
/**
 * @brief Convenience method: generate signature directly from .zcd file.
 */
std::string DataManager::signatureFromLengthIndicated(const std::string& zcdPath) 
{
    DataManager mgr;
    mgr.processFromLengthIndicated(zcdPath);
    return mgr.signature();
}
/**
 * @brief Convenience method: generate signature from blocked sequence (.zcb) file.
 */
std::string DataManager::signatureFromBlockedSequence(const std::string& zcbPath)
{
    DataManager mgr;
    mgr.processFromBlockedSequence(zcbPath);
    return mgr.signature();
}
/**
 * @brief Compares signatures from two files to confirm identical results.
 * @param fileA First file path.
 * @param fileB Second file path.
 * @param fileAType 0=CSV, 1=ZCD, 2=ZCB.
 * @param fileBType 0=CSV, 1=ZCD, 2=ZCB.
 * @return true if both datasets produce identical signatures.
 */
bool DataManager::verifyIdenticalResults(const std::string& fileA,
                                         const std::string& fileB,
                                         const uint8_t fileAType,
                                            const uint8_t fileBType) 
{
    std::string sigA;
    std::string sigB;
    switch (fileAType)
    {
        case 0:
        {
             sigA = signatureFromCsv(fileA);
             break;
        }
        case 1:
        {
            sigA = signatureFromLengthIndicated(fileA);
            break;
        }
        case 2:
        {
             sigA = signatureFromBlockedSequence(fileA);
             break;
        }
        default:
        {
            std::cerr << "Not a recognized signature." << std::endl;
            return false;
        }
    }

    switch (fileBType)
    {
        case 0:
        {
             sigB = signatureFromCsv(fileB);
             break;
        }
        case 1:
        {
            sigB = signatureFromLengthIndicated(fileB);
            break;
        }
        case 2:
        {
             sigB = signatureFromBlockedSequence(fileB);
             break;
        }
        default:
        {
            std::cerr << "Not a recognized signature." << std::endl;
            return false;
        }

    }
    return sigA == sigB;
}
/**
 * @brief Processes ZIP code data from a blocked sequence-set (.zcb) file.
 * @param inFile Path to the .zcb file.
 * @return Number of processed records.
 */
std::size_t DataManager::processFromBlockedSequence(const std::string& inFile)
{
    stateExtremes_.clear();

    HeaderBuffer headerBuffer;
    HeaderRecord header;
    if (!headerBuffer.readHeader(inFile, header)) 
    {
        std::cout<< headerBuffer.getLastError() << std::endl;
        throw std::runtime_error("Failed to read header");
    }

    BlockBuffer blockBuffer;
    if (!blockBuffer.openFile(inFile, header.getHeaderSize())) 
    {
        throw std::runtime_error("Failed to open blocked file");
    }

    std::size_t processed = 0;

    uint32_t currentRBN = header.getSequenceSetListRBN();

     while (currentRBN != 0) 
     {
        ActiveBlock block = blockBuffer.loadActiveBlockAtRBN(currentRBN, header.getBlockSize(), header.getHeaderSize());
        
        // Unpack records from block
        std::vector<ZipCodeRecord> records;
        RecordBuffer recBuf;
        recBuf.unpackBlock(block.data, records);
        
        // Process each record
        for (const auto& rec : records) 
        {
            processRecord(rec);
            ++processed;
        }
        
        // Move to next block
        currentRBN = block.succeedingRBN;
    }
    
    blockBuffer.closeFile();
    return processed;
}
