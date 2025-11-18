#ifndef BLOCK_H
#define BLOCK_H

#include "stdint.h"
#include <vector>

/**
 * @struct ActiveBlock
 * @brief Represents an active (in-use) block in the blocked sequence set.
 *
 * @details
 * Active blocks contain:
 *  - recordCount: number of stored records (> 0)
 *  - precedingRBN and succeedingRBN: logical links
 *  - data: packed record payload
 */
struct ActiveBlock
{
    /**
     * @brief Number of valid records stored in this block.
     *
     * Note: This is technically redundant because the number
     * of records can also be inferred after unpacking the data.
     */
    uint16_t recordCount; 
    /**
     * @brief RBN (Relative Block Number) of the previous active block.
     */
    uint32_t precedingRBN;
    /**
     * @brief RBN of the next active block.
     */ 
    uint32_t succeedingRBN; 
     /**
     * @brief Raw record data for this block.
     *
     * Records are length-indicated and packed together.
     */
    std::vector<char> data; 
    /**
     * @brief Computes the true size of the block (metadata + real data).
     *
     * Removes trailing padding bytes (0xFF).
     *
     * @return Total size in bytes.
     */
    size_t getTotalSize() const 
    {
        size_t actualDataSize = data.size();
        for(size_t i = data.size(); i > 0; --i)
         {
            if(data[i-1] != '\xFF') 
            {
                actualDataSize = i;
                break;
            }
        }
        return 10 + actualDataSize;  
    }
};

/**
 * @struct AvailBlock
 * @brief Represents a freed block on the avail list.
 *
 * @details
 * Avail blocks contain:
 *  - recordCount = 0
 *  - link to next avail block
 *  - padding to fill remaining block space
 */
struct AvailBlock
{
      /**
     * @brief Must always be 0 for avail blocks.
     */
    uint16_t recordCount; 
     /**
     * @brief RBN of the next avail block.
     */
    uint32_t succeedingRBN;
    /**
     * @brief Padding bytes used to fill the block to its fixed size.
     */
    std::vector<char> padding;
     /**
     * @brief Returns the total size of the block (metadata + padding).
     */
    size_t getTotalSize() const 
    {
        return 6 + padding.size(); 
    }
};

#endif
