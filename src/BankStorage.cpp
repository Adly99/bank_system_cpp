#include "BankStorage.hpp"

#include <fstream>
#include <sstream>
#include <vector>

namespace {

/**
 * @brief Escapes special characters for the text snapshot format.
 * @param value Raw text value to escape.
 * @return Escaped text safe for a single-line storage record.
 */
std::string escapeField(const std::string& value) {
    std::string escaped;

    for (std::size_t index = 0; index < value.size(); ++index) {
        const char character = value[index];
        if (character == '\\') {
            escaped += "\\\\";
        } else if (character == '\t') {
            escaped += "\\t";
        } else if (character == '\n') {
            escaped += "\\n";
        } else if (character == '\r') {
            escaped += "\\r";
        } else {
            escaped += character;
        }
    }

    return escaped;
}

/**
 * @brief Restores escaped text from the snapshot format.
 * @param value Escaped storage field value.
 * @return Unescaped runtime text.
 */
std::string unescapeField(const std::string& value) {
    std::string unescaped;

    for (std::size_t index = 0; index < value.size(); ++index) {
        if (value[index] != '\\' || index + 1U >= value.size()) {
            unescaped += value[index];
            continue;
        }

        ++index;
        if (value[index] == 't') {
            unescaped += '\t';
        } else if (value[index] == 'n') {
            unescaped += '\n';
        } else if (value[index] == 'r') {
            unescaped += '\r';
        } else {
            unescaped += value[index];
        }
    }

    return unescaped;
}

/**
 * @brief Parses a tab-separated key/value line.
 * @param line Input line from the snapshot file.
 * @param key Parsed key output.
 * @param value Parsed value output.
 * @return `true` when the line matched the expected format, otherwise `false`.
 */
bool splitKeyValue(const std::string& line, std::string& key, std::string& value) {
    const std::size_t separator = line.find('\t');
    if (separator == std::string::npos) {
        return false;
    }

    key = line.substr(0, separator);
    value = line.substr(separator + 1U);
    return true;
}

/**
 * @brief Parses a floating-point value from text.
 * @param text Source text to parse.
 * @param value Parsed numeric output.
 * @return `true` when parsing succeeds, otherwise `false`.
 */
bool parseDouble(const std::string& text, double& value) {
    std::stringstream parser(text);
    char trailing = '\0';
    if (parser >> value && !(parser >> trailing)) {
        return true;
    }

    return false;
}

/**
 * @brief Parses a boolean value encoded as `0` or `1`.
 * @param text Source text to parse.
 * @param value Parsed boolean output.
 * @return `true` when parsing succeeds, otherwise `false`.
 */
bool parseBool(const std::string& text, bool& value) {
    if (text == "1") {
        value = true;
        return true;
    }

    if (text == "0") {
        value = false;
        return true;
    }

    return false;
}

/**
 * @struct LoadedAccount
 * @brief Temporary representation of one persisted account entry.
 */
struct LoadedAccount {
    std::string accountNumber;
    std::string ownerName;
    AccountType accountType;
    bool active;
    double balance;
    std::vector<std::string> history;
};

}  // namespace

/**
 * @brief Writes the full bank state to a file.
 * @param bank Bank instance to serialize.
 * @param filePath Destination file path.
 * @return `true` when the file was written successfully, otherwise `false`.
 */
bool BankStorage::saveToFile(const Bank& bank, const std::string& filePath) {
    std::ofstream output(filePath.c_str(), std::ios::out | std::ios::trunc);
    if (!output) {
        return false;
    }

    output << "BANK_SYSTEM_SNAPSHOT_V1\n";

    const std::map<std::string, BankAccount>& accounts = bank.getAccounts();
    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts.begin(); iterator != accounts.end();
         ++iterator) {
        const BankAccount& account = iterator->second;

        output << "ACCOUNT\n";
        output << "NUMBER\t" << escapeField(account.getAccountNumber()) << '\n';
        output << "OWNER\t" << escapeField(account.getOwnerName()) << '\n';
        output << "TYPE\t" << escapeField(accountTypeToString(account.getAccountType())) << '\n';
        output << "ACTIVE\t" << (account.isActive() ? "1" : "0") << '\n';
        output << "BALANCE\t" << account.getBalance() << '\n';
        output << "HISTORY_COUNT\t" << account.getTransactionCount() << '\n';

        const std::vector<std::string>& history = account.getTransactionHistory();
        for (std::size_t index = 0; index < history.size(); ++index) {
            output << "HISTORY\t" << escapeField(history[index]) << '\n';
        }

        output << "END_ACCOUNT\n";
    }

    return true;
}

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
bool BankStorage::loadFromFile(Bank& bank, const std::string& filePath) {
    std::ifstream input(filePath.c_str());
    if (!input) {
        return false;
    }

    std::string line;
    if (!std::getline(input, line) || line != "BANK_SYSTEM_SNAPSHOT_V1") {
        return false;
    }

    std::vector<LoadedAccount> loadedAccounts;
    LoadedAccount currentAccount;
    bool inAccount = false;
    bool hasNumber = false;
    bool hasOwner = false;
    bool hasType = false;
    bool hasActive = false;
    bool hasBalance = false;

    while (std::getline(input, line)) {
        if (line == "ACCOUNT") {
            currentAccount = LoadedAccount();
            currentAccount.accountType = AccountType::Checking;
            currentAccount.active = true;
            currentAccount.balance = 0.0;
            currentAccount.history.clear();
            inAccount = true;
            hasNumber = false;
            hasOwner = false;
            hasType = false;
            hasActive = false;
            hasBalance = false;
            continue;
        }

        if (line == "END_ACCOUNT") {
            if (!inAccount || !hasNumber || !hasOwner || !hasType || !hasActive || !hasBalance) {
                return false;
            }

            loadedAccounts.push_back(currentAccount);
            inAccount = false;
            continue;
        }

        if (!inAccount) {
            continue;
        }

        std::string key;
        std::string value;
        if (!splitKeyValue(line, key, value)) {
            return false;
        }

        if (key == "NUMBER") {
            currentAccount.accountNumber = unescapeField(value);
            hasNumber = true;
        } else if (key == "OWNER") {
            currentAccount.ownerName = unescapeField(value);
            hasOwner = true;
        } else if (key == "TYPE") {
            if (!accountTypeFromString(unescapeField(value), currentAccount.accountType)) {
                return false;
            }
            hasType = true;
        } else if (key == "ACTIVE") {
            if (!parseBool(value, currentAccount.active)) {
                return false;
            }
            hasActive = true;
        } else if (key == "BALANCE") {
            if (!parseDouble(value, currentAccount.balance)) {
                return false;
            }
            hasBalance = true;
        } else if (key == "HISTORY") {
            currentAccount.history.push_back(unescapeField(value));
        }
    }

    if (inAccount) {
        return false;
    }

    Bank importedBank;
    for (std::size_t index = 0; index < loadedAccounts.size(); ++index) {
        const LoadedAccount& account = loadedAccounts[index];
        if (!importedBank.restoreAccount(account.accountNumber,
                                         account.ownerName,
                                         account.accountType,
                                         account.balance,
                                         account.active,
                                         account.history)) {
            return false;
        }
    }

    bank.clearAccounts();
    const std::map<std::string, BankAccount>& importedAccounts = importedBank.getAccounts();
    for (std::map<std::string, BankAccount>::const_iterator iterator = importedAccounts.begin();
         iterator != importedAccounts.end();
         ++iterator) {
        const BankAccount& account = iterator->second;
        bank.restoreAccount(account.getAccountNumber(),
                            account.getOwnerName(),
                            account.getAccountType(),
                            account.getBalance(),
                            account.isActive(),
                            account.getTransactionHistory());
    }

    return true;
}
