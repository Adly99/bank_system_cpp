#include "Bank.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace {

/**
 * @brief Produces a lower-case copy of a string.
 * @param text Source text to normalize.
 * @return Lower-case version of the input text.
 */
std::string toLowerCopy(const std::string& text) {
    std::string normalized = text;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return normalized;
}

}  // namespace

/**
 * @brief Creates a new account when the account number is unused.
 * @param accountNumber Unique account identifier.
 * @param ownerName Name of the account owner.
 * @param accountType Category of account to create.
 * @param initialDeposit Optional opening deposit.
 * @return `true` when the account is created, otherwise `false`.
 *
 * @pre `accountNumber` and `ownerName` should not be empty.
 * @post On success, a new account exists in the internal registry.
 */
bool Bank::createAccount(const std::string& accountNumber,
                         const std::string& ownerName,
                         AccountType accountType,
                         double initialDeposit) {
    if (accountNumber.empty() || ownerName.empty() || initialDeposit < 0.0 || accounts_.count(accountNumber) != 0U) {
        return false;
    }

    accounts_.emplace(std::piecewise_construct,
                      std::forward_as_tuple(accountNumber),
                      std::forward_as_tuple(accountNumber, ownerName, accountType, initialDeposit));
    return true;
}

/**
 * @brief Deposits money into an existing account.
 * @param accountNumber Identifier of the target account.
 * @param amount Amount to deposit.
 * @return `true` when the deposit succeeds, otherwise `false`.
 */
bool Bank::deposit(const std::string& accountNumber, double amount) {
    BankAccount* account = findAccount(accountNumber);
    return account != nullptr && account->deposit(amount);
}

/**
 * @brief Withdraws money from an existing account.
 * @param accountNumber Identifier of the target account.
 * @param amount Amount to withdraw.
 * @return `true` when the withdrawal succeeds, otherwise `false`.
 */
bool Bank::withdraw(const std::string& accountNumber, double amount) {
    BankAccount* account = findAccount(accountNumber);
    return account != nullptr && account->withdraw(amount);
}

/**
 * @brief Transfers money between two existing accounts.
 * @param fromAccountNumber Identifier of the source account.
 * @param toAccountNumber Identifier of the destination account.
 * @param amount Amount to transfer.
 * @return `true` when the transfer succeeds, otherwise `false`.
 *
 * @details
 * The method first withdraws funds from the source account. If the deposit
 * into the destination account fails unexpectedly, the source account is
 * restored with a rollback entry.
 */
bool Bank::transfer(const std::string& fromAccountNumber, const std::string& toAccountNumber, double amount) {
    if (fromAccountNumber == toAccountNumber || amount <= 0.0) {
        return false;
    }

    BankAccount* source = findAccount(fromAccountNumber);
    BankAccount* destination = findAccount(toAccountNumber);

    if (source == nullptr || destination == nullptr) {
        return false;
    }

    if (!source->withdraw(amount, "Transfer to " + toAccountNumber)) {
        return false;
    }

    if (!destination->deposit(amount, "Transfer from " + fromAccountNumber)) {
        source->deposit(amount, "Transfer rollback");
        return false;
    }

    return true;
}

/**
 * @brief Applies savings interest to a specific account.
 * @param accountNumber Identifier of the account to credit.
 * @param ratePercent Interest rate percentage to apply.
 * @return `true` when the interest credit succeeds, otherwise `false`.
 *
 * @details
 * This sample implementation only allows interest on savings accounts.
 */
bool Bank::applyInterest(const std::string& accountNumber, double ratePercent) {
    BankAccount* account = findAccount(accountNumber);
    return account != nullptr && account->applyInterest(ratePercent, "Savings interest");
}

/**
 * @brief Charges a maintenance or service fee to an account.
 * @param accountNumber Identifier of the account to charge.
 * @param amount Fee amount to withdraw.
 * @return `true` when the fee charge succeeds, otherwise `false`.
 */
bool Bank::chargeFee(const std::string& accountNumber, double amount) {
    BankAccount* account = findAccount(accountNumber);
    return account != nullptr && account->chargeFee(amount, "Monthly maintenance fee");
}

/**
 * @brief Closes an account when its balance is zero.
 * @param accountNumber Identifier of the account to close.
 * @return `true` when the account is closed, otherwise `false`.
 */
bool Bank::closeAccount(const std::string& accountNumber) {
    BankAccount* account = findAccount(accountNumber);
    return account != nullptr && account->closeAccount();
}

/**
 * @brief Finds an account by account number.
 * @param accountNumber Identifier of the account to search for.
 * @return Pointer to the account when found, otherwise `nullptr`.
 */
BankAccount* Bank::findAccount(const std::string& accountNumber) {
    std::map<std::string, BankAccount>::iterator iterator = accounts_.find(accountNumber);
    return iterator == accounts_.end() ? nullptr : &iterator->second;
}

/**
 * @brief Finds an account by account number.
 * @param accountNumber Identifier of the account to search for.
 * @return Constant pointer to the account when found, otherwise `nullptr`.
 */
const BankAccount* Bank::findAccount(const std::string& accountNumber) const {
    std::map<std::string, BankAccount>::const_iterator iterator = accounts_.find(accountNumber);
    return iterator == accounts_.end() ? nullptr : &iterator->second;
}

/**
 * @brief Restores an account into the bank from persisted data.
 * @param accountNumber Unique account identifier.
 * @param ownerName Name of the account owner.
 * @param accountType Category of account to restore.
 * @param balance Balance value to restore.
 * @param active Whether the restored account should remain active.
 * @param history Serialized transaction history entries.
 * @return `true` when the account was restored, otherwise `false`.
 *
 * @details
 * This method exists primarily for file loading and import scenarios. It
 * bypasses normal transactional reconstruction and restores the exact
 * persisted state directly into a fresh account object.
 */
bool Bank::restoreAccount(const std::string& accountNumber,
                          const std::string& ownerName,
                          AccountType accountType,
                          double balance,
                          bool active,
                          const std::vector<std::string>& history) {
    if (accountNumber.empty() || ownerName.empty() || balance < 0.0 || accounts_.count(accountNumber) != 0U) {
        return false;
    }

    std::pair<std::map<std::string, BankAccount>::iterator, bool> insertion = accounts_.emplace(
        std::piecewise_construct,
        std::forward_as_tuple(accountNumber),
        std::forward_as_tuple(accountNumber, ownerName, accountType, balance));

    if (!insertion.second) {
        return false;
    }

    insertion.first->second.restoreState(balance, active, history);
    return true;
}

/**
 * @brief Searches accounts by owner name.
 * @param ownerName Owner name or partial owner text to search for.
 * @return Vector of matching account pointers.
 *
 * @details
 * Matching is case-insensitive and uses substring comparison. Returned
 * pointers remain valid while the corresponding accounts stay stored in the bank.
 */
std::vector<const BankAccount*> Bank::findAccountsByOwner(const std::string& ownerName) const {
    std::vector<const BankAccount*> matches;
    const std::string normalizedNeedle = toLowerCopy(ownerName);

    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts_.begin(); iterator != accounts_.end();
         ++iterator) {
        const BankAccount& account = iterator->second;
        const std::string normalizedOwner = toLowerCopy(account.getOwnerName());

        if (!normalizedNeedle.empty() && normalizedOwner.find(normalizedNeedle) != std::string::npos) {
            matches.push_back(&account);
        }
    }

    return matches;
}

/**
 * @brief Returns the total balance held by all stored accounts.
 * @return Sum of balances across the account registry.
 */
double Bank::getTotalBankBalance() const {
    double totalBalance = 0.0;

    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts_.begin(); iterator != accounts_.end();
         ++iterator) {
        totalBalance += iterator->second.getBalance();
    }

    return totalBalance;
}

/**
 * @brief Returns the total number of stored accounts.
 * @return Number of accounts currently registered in the bank.
 */
std::size_t Bank::getTotalAccountCount() const {
    return accounts_.size();
}

/**
 * @brief Returns the number of active accounts.
 * @return Count of accounts that are still open for operations.
 */
std::size_t Bank::getActiveAccountCount() const {
    std::size_t activeCount = 0U;

    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts_.begin(); iterator != accounts_.end();
         ++iterator) {
        if (iterator->second.isActive()) {
            ++activeCount;
        }
    }

    return activeCount;
}

/**
 * @brief Returns the number of accounts of a specific type.
 * @param accountType Type to count.
 * @return Number of matching accounts.
 */
std::size_t Bank::getAccountCountByType(AccountType accountType) const {
    std::size_t count = 0U;

    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts_.begin(); iterator != accounts_.end();
         ++iterator) {
        if (iterator->second.getAccountType() == accountType) {
            ++count;
        }
    }

    return count;
}

/**
 * @brief Returns the total number of transaction entries across all accounts.
 * @return Aggregate count of stored transaction history lines.
 */
std::size_t Bank::getTotalTransactionCount() const {
    std::size_t totalTransactions = 0U;

    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts_.begin(); iterator != accounts_.end();
         ++iterator) {
        totalTransactions += iterator->second.getTransactionCount();
    }

    return totalTransactions;
}

/**
 * @brief Returns all stored accounts.
 * @return Read-only access to the internal account container.
 */
const std::map<std::string, BankAccount>& Bank::getAccounts() const {
    return accounts_;
}

/**
 * @brief Removes all accounts from the bank.
 *
 * @details
 * This is mainly used before loading a persisted bank snapshot.
 */
void Bank::clearAccounts() {
    accounts_.clear();
}
