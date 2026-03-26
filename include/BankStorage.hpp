#ifndef BANK_STORAGE_HPP
#define BANK_STORAGE_HPP

#include "Bank.hpp"

#include <string>

/**
 * @class BankStorage
 * @brief Saves and loads bank data using a simple text-based snapshot format.
 *
 * @details
 * The storage format is intentionally human-readable and lightweight so the
 * sample project stays dependency-free. A saved snapshot stores account
 * metadata, activity status, balance, and transaction history.
 */
class BankStorage {
public:
    /**
     * @brief Writes the full bank state to a file.
     * @param bank Bank instance to serialize.
     * @param filePath Destination file path.
     * @return `true` when the file was written successfully, otherwise `false`.
     */
    static bool saveToFile(const Bank& bank, const std::string& filePath);

    /**
     * @brief Loads bank state from a file, replacing current accounts.
     * @param bank Bank instance to populate.
     * @param filePath Source file path.
     * @return `true` when the file was parsed and applied successfully, otherwise `false`.
     *
     * @details
     * Existing accounts are cleared only after the input file has been parsed
     * successfully into memory.
     */
    static bool loadFromFile(Bank& bank, const std::string& filePath);
};

#endif
