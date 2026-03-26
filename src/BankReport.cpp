#include "BankReport.hpp"

#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>

namespace {

/**
 * @brief Formats a monetary amount with two decimal places.
 * @param amount Amount to format.
 * @return Fixed-point string representation.
 */
std::string formatMoney(double amount) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << amount;
    return stream.str();
}

/**
 * @brief Escapes one CSV field according to basic RFC 4180 rules.
 * @param value Raw field text.
 * @return CSV-safe field value.
 */
std::string escapeCsvField(const std::string& value) {
    bool requiresQuotes = false;
    std::string escaped;

    for (std::size_t index = 0; index < value.size(); ++index) {
        const char character = value[index];
        if (character == '"' || character == ',' || character == '\n' || character == '\r') {
            requiresQuotes = true;
        }

        if (character == '"') {
            escaped += "\"\"";
        } else {
            escaped += character;
        }
    }

    if (!requiresQuotes) {
        return escaped;
    }

    return "\"" + escaped + "\"";
}

/**
 * @brief Writes text content to a file path.
 * @param content Text to write.
 * @param filePath Destination file path.
 * @return `true` when the file write succeeds, otherwise `false`.
 */
bool writeTextFile(const std::string& content, const std::string& filePath) {
    std::ofstream output(filePath.c_str(), std::ios::out | std::ios::trunc);
    if (!output) {
        return false;
    }

    output << content;
    return true;
}

}  // namespace

/**
 * @brief Builds a multi-line report containing bank and account statistics.
 * @param bank Bank instance to summarize.
 * @return Formatted report text.
 */
std::string BankReport::buildSummaryReport(const Bank& bank) {
    std::ostringstream report;
    const std::map<std::string, BankAccount>& accounts = bank.getAccounts();
    const std::size_t totalAccounts = bank.getTotalAccountCount();
    const std::size_t activeAccounts = bank.getActiveAccountCount();
    const std::size_t closedAccounts = totalAccounts - activeAccounts;
    const double totalBalance = bank.getTotalBankBalance();
    const double averageBalance = totalAccounts == 0U ? 0.0 : totalBalance / static_cast<double>(totalAccounts);

    const BankAccount* highestBalanceAccount = nullptr;
    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts.begin(); iterator != accounts.end();
         ++iterator) {
        if (highestBalanceAccount == nullptr ||
            iterator->second.getBalance() > highestBalanceAccount->getBalance()) {
            highestBalanceAccount = &iterator->second;
        }
    }

    report << "Bank Summary Report\n";
    report << "===================\n";
    report << "Total accounts     : " << totalAccounts << '\n';
    report << "Active accounts    : " << activeAccounts << '\n';
    report << "Closed accounts    : " << closedAccounts << '\n';
    report << "Checking accounts  : " << bank.getAccountCountByType(AccountType::Checking) << '\n';
    report << "Savings accounts   : " << bank.getAccountCountByType(AccountType::Savings) << '\n';
    report << "Total balance      : $" << formatMoney(totalBalance) << '\n';
    report << "Average balance    : $" << formatMoney(averageBalance) << '\n';
    report << "Transactions       : " << bank.getTotalTransactionCount() << "\n\n";

    if (highestBalanceAccount != nullptr) {
        report << "Highest balance    : " << highestBalanceAccount->getAccountNumber() << " | "
               << highestBalanceAccount->getOwnerName() << " | $" << formatMoney(highestBalanceAccount->getBalance())
               << "\n\n";
    }

    report << "Accounts\n";
    report << "--------\n";

    if (accounts.empty()) {
        report << "No accounts available.\n";
        return report.str();
    }

    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts.begin(); iterator != accounts.end();
         ++iterator) {
        report << iterator->second.getSummaryLine() << '\n';
    }

    return report.str();
}

/**
 * @brief Exports a summary report to a text file.
 * @param bank Bank instance to summarize.
 * @param filePath Destination file path.
 * @return `true` when the report file was written successfully, otherwise `false`.
 */
bool BankReport::exportSummaryReport(const Bank& bank, const std::string& filePath) {
    return writeTextFile(BankReport::buildSummaryReport(bank), filePath);
}

/**
 * @brief Builds a detailed statement for one account.
 * @param bank Bank instance that owns the account.
 * @param accountNumber Identifier of the account to export.
 * @return Formatted statement text, or an empty string when the account is missing.
 */
std::string BankReport::buildAccountStatement(const Bank& bank, const std::string& accountNumber) {
    const BankAccount* account = bank.findAccount(accountNumber);
    if (account == nullptr) {
        return std::string();
    }

    std::ostringstream report;
    report << "Account Statement\n";
    report << "=================\n";
    report << "Account number    : " << account->getAccountNumber() << '\n';
    report << "Owner name        : " << account->getOwnerName() << '\n';
    report << "Account type      : " << accountTypeToString(account->getAccountType()) << '\n';
    report << "Status            : " << (account->isActive() ? "Active" : "Closed") << '\n';
    report << "Current balance   : $" << formatMoney(account->getBalance()) << '\n';
    report << "History entries   : " << account->getTransactionCount() << "\n\n";
    report << "Transaction History\n";
    report << "-------------------\n";

    const std::vector<std::string>& history = account->getTransactionHistory();
    if (history.empty()) {
        report << "No transaction history available.\n";
        return report.str();
    }

    for (std::size_t index = 0; index < history.size(); ++index) {
        report << (index + 1U) << ". " << history[index] << '\n';
    }

    return report.str();
}

/**
 * @brief Exports a detailed statement for one account to a text file.
 * @param bank Bank instance that owns the account.
 * @param accountNumber Identifier of the account to export.
 * @param filePath Destination file path.
 * @return `true` when the statement file was written successfully, otherwise `false`.
 */
bool BankReport::exportAccountStatement(const Bank& bank, const std::string& accountNumber, const std::string& filePath) {
    const std::string statement = BankReport::buildAccountStatement(bank, accountNumber);
    if (statement.empty()) {
        return false;
    }

    return writeTextFile(statement, filePath);
}

/**
 * @brief Builds a CSV table describing all stored accounts.
 * @param bank Bank instance to summarize.
 * @return CSV text containing one row per account.
 */
std::string BankReport::buildAccountsCsv(const Bank& bank) {
    std::ostringstream report;
    report << "AccountNumber,OwnerName,AccountType,Status,Balance,TransactionCount\n";

    const std::map<std::string, BankAccount>& accounts = bank.getAccounts();
    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts.begin(); iterator != accounts.end();
         ++iterator) {
        const BankAccount& account = iterator->second;
        report << escapeCsvField(account.getAccountNumber()) << ','
               << escapeCsvField(account.getOwnerName()) << ','
               << escapeCsvField(accountTypeToString(account.getAccountType())) << ','
               << escapeCsvField(account.isActive() ? "Active" : "Closed") << ','
               << formatMoney(account.getBalance()) << ','
               << account.getTransactionCount() << '\n';
    }

    return report.str();
}

/**
 * @brief Exports the bank account list as CSV.
 * @param bank Bank instance to export.
 * @param filePath Destination file path.
 * @return `true` when the CSV file was written successfully, otherwise `false`.
 */
bool BankReport::exportAccountsCsv(const Bank& bank, const std::string& filePath) {
    return writeTextFile(BankReport::buildAccountsCsv(bank), filePath);
}
