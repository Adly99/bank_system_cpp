#ifndef BANK_REPORT_HPP
#define BANK_REPORT_HPP

#include "Bank.hpp"

#include <string>

/**
 * @class BankReport
 * @brief Generates formatted summary reports for the bank system.
 *
 * @details
 * Reports are plain-text so they can be viewed in a terminal, saved to files,
 * or attached to simple automation flows without extra formatting libraries.
 */
class BankReport {
public:
    /**
     * @brief Builds a multi-line report containing bank and account statistics.
     * @param bank Bank instance to summarize.
     * @return Formatted report text.
     */
    static std::string buildSummaryReport(const Bank& bank);

    /**
     * @brief Exports a summary report to a text file.
     * @param bank Bank instance to summarize.
     * @param filePath Destination file path.
     * @return `true` when the report file was written successfully, otherwise `false`.
     */
    static bool exportSummaryReport(const Bank& bank, const std::string& filePath);

    /**
     * @brief Builds a detailed statement for one account.
     * @param bank Bank instance that owns the account.
     * @param accountNumber Identifier of the account to export.
     * @return Formatted statement text, or an empty string when the account is missing.
     */
    static std::string buildAccountStatement(const Bank& bank, const std::string& accountNumber);

    /**
     * @brief Exports a detailed statement for one account to a text file.
     * @param bank Bank instance that owns the account.
     * @param accountNumber Identifier of the account to export.
     * @param filePath Destination file path.
     * @return `true` when the statement file was written successfully, otherwise `false`.
     */
    static bool exportAccountStatement(const Bank& bank, const std::string& accountNumber, const std::string& filePath);

    /**
     * @brief Builds a CSV table describing all stored accounts.
     * @param bank Bank instance to summarize.
     * @return CSV text containing one row per account.
     */
    static std::string buildAccountsCsv(const Bank& bank);

    /**
     * @brief Exports the bank account list as CSV.
     * @param bank Bank instance to export.
     * @param filePath Destination file path.
     * @return `true` when the CSV file was written successfully, otherwise `false`.
     */
    static bool exportAccountsCsv(const Bank& bank, const std::string& filePath);
};

#endif
