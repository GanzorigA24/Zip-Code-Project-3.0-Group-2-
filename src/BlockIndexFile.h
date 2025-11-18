/**
 * @file BlockIndexFile.h
 * @brief Declares the BlockIndexFile class used to manage the simple primary key index
 *        for the blocked sequence set (BSS) structure.
 */

#ifndef BLOCK_INDEX_FILE_H
#define BLOCK_INDEX_FILE_H

#include "stdint.h"
#include "BlockBuffer.h"
#include <iostream>
#include <fstream>
#include <vector>


/**
 * @struct IndexEntry
 * @brief Represents a single entry in the simple primary key index.
 *
 * Each entry stores:
 *  - key:        Highest Zip Code key in the corresponding block
 *  - recordRBN:  RBN of the block containing the key
 *  - previousRBN: Previous index entry (optional)
 *  - nextRBN:     Next index entry (optional)
 */
struct  IndexEntry
{
    uint32_t key; // The key for the index entry
    uint32_t recordRBN; // The RBN of the record in the data file
    uint32_t previousRBN; //previous RBN
    uint32_t nextRBN; //next RBN
};

/**
 * @class BlockIndexFile
 * @brief Manages creation, reading, writing, and searching of the simple primary key index.
 *
 * This class supports:
 *  - Loading the index from a blocked sequence set
 *  - Writing the index to a file
 *  - Reading the index back into memory
 *  - Searching for a block by Zip Code
 */
class BlockIndexFile
{
public:
    /**
     * @brief Default constructor
     */
    BlockIndexFile();

    /**
     * @brief Destructor
     */
    ~BlockIndexFile();

    /**
    * @brief Adds an index entry to the index file
    * @param entry The index entry to add
    */
    void addIndexEntry(const IndexEntry& entry);

    /**
     * @brief Writes the index entries to a file
     * @param filename The name of the file to write to
     * @returns true if write was successful, false otherwise
     */
    bool write(const std::string& filename);

    /**
     * @brief Reads index entries from a file
     * @param filename The name of the file to read from
     * @returns true if read was successful, false otherwise
     */
    bool read(const std::string& filename);

    /**
     * @brief Creates an Index file from a block formatted Zip Code file.
     * @param zcbFilePath The file path to the .zcb blocked file.
     * @param blockSize The size of the blocks within the file in bytes.
     * @param headerSize The size of the file header in bytes.
     * @param sequenceSetHead The head of the ActiveBlock linked list.
     */
    bool createIndexFromBlockedFile(const std::string& zcbFilePath,
                                               uint32_t blockSize,
                                               size_t headerSize,
                                               uint32_t sequenceSetHead);

    /**
     * @brief Find RBN for block containing the given zip code
     * @param zipCode zipCode Zip code to search for
     * @return RBN of block that should contain this zip (or -1 if not found)
     */
    uint32_t findRBNForKey(const uint32_t zipCode) const;

private:
    std::vector<IndexEntry> indexEntries; // Vector of index entries


};

#endif // BLOCK_INDEX_FILE_H