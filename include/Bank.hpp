#ifndef BANK_HPP
#define BANK_HPP

#include "BankAccount.hpp"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

/**
 * @class Bank
 * @brief Manages a collection of accounts and higher-level banking operations.
 *
 * @details
 * `Bank` acts as the service layer for the console application. It owns all
 * accounts, coordinates multi-account actions such as transfers, and exposes
 * aggregate statistics used in reports and summaries.
 */
class Bank {
public:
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
    bool createAccount(const std::string& accountNumber,
                       const std::string& ownerName,
                       AccountType accountType = AccountType::Checking,
                       double initialDeposit = 0.0);

    /**
     * @brief Deposits money into an existing account.
     * @param accountNumber Identifier of the target account.
     * @param amount Amount to deposit.
     * @return `true` when the deposit succeeds, otherwise `false`.
     */
    bool deposit(const std::string& accountNumber, double amount);

    /**
     * @brief Withdraws money from an existing account.
     * @param accountNumber Identifier of the target account.
     * @param amount Amount to withdraw.
     * @return `true` when the withdrawal succeeds, otherwise `false`.
     */
    bool withdraw(const std::string& accountNumber, double amount);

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
    bool transfer(const std::string& fromAccountNumber, const std::string& toAccountNumber, double amount);

    /**
     * @brief Applies savings interest to a specific account.
     * @param accountNumber Identifier of the account to credit.
     * @param ratePercent Interest rate percentage to apply.
     * @return `true` when the interest credit succeeds, otherwise `false`.
     *
     * @details
     * This sample implementation only allows interest on savings accounts.
     */
    bool applyInterest(const std::string& accountNumber, double ratePercent);

    /**
     * @brief Charges a maintenance or service fee to an account.
     * @param accountNumber Identifier of the account to charge.
     * @param amount Fee amount to withdraw.
     * @return `true` when the fee charge succeeds, otherwise `false`.
     */
    bool chargeFee(const std::string& accountNumber, double amount);

    /**
     * @brief Closes an account when its balance is zero.
     * @param accountNumber Identifier of the account to close.
     * @return `true` when the account is closed, otherwise `false`.
     */
    bool closeAccount(const std::string& accountNumber);

    /**
     * @brief Finds an account by account number.
     * @param accountNumber Identifier of the account to search for.
     * @return Pointer to the account when found, otherwise `nullptr`.
     */
    BankAccount* findAccount(const std::string& accountNumber);

    /**
     * @brief Finds an account by account number.
     * @param accountNumber Identifier of the account to search for.
     * @return Constant pointer to the account when found, otherwise `nullptr`.
     */
    const BankAccount* findAccount(const std::string& accountNumber) const;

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
    bool restoreAccount(const std::string& accountNumber,
                        const std::string& ownerName,
                        AccountType accountType,
                        double balance,
                        bool active,
                        const std::vector<std::string>& history);

    /**
     * @brief Searches accounts by owner name.
     * @param ownerName Owner name or partial owner text to search for.
     * @return Vector of matching account pointers.
     *
     * @details
     * Matching is case-insensitive and uses substring comparison. Returned
     * pointers remain valid while the corresponding accounts stay stored in the bank.
     */
    std::vector<const BankAccount*> findAccountsByOwner(const std::string& ownerName) const;

    /**
     * @brief Returns the total balance held by all stored accounts.
     * @return Sum of balances across the account registry.
     */
    double getTotalBankBalance() const;

    /**
     * @brief Returns the total number of stored accounts.
     * @return Number of accounts currently registered in the bank.
     */
    std::size_t getTotalAccountCount() const;

    /**
     * @brief Returns the number of active accounts.
     * @return Count of accounts that are still open for operations.
     */
    std::size_t getActiveAccountCount() const;

    /**
     * @brief Returns the number of accounts of a specific type.
     * @param accountType Type to count.
     * @return Number of matching accounts.
     */
    std::size_t getAccountCountByType(AccountType accountType) const;

    /**
     * @brief Returns the total number of transaction entries across all accounts.
     * @return Aggregate count of stored transaction history lines.
     */
    std::size_t getTotalTransactionCount() const;

    /**
     * @brief Returns all stored accounts.
     * @return Read-only access to the internal account container.
     */
    const std::map<std::string, BankAccount>& getAccounts() const;

    /**
     * @brief Removes all accounts from the bank.
     *
     * @details
     * This is mainly used before loading a persisted bank snapshot.
     */
    void clearAccounts();

private:
    std::map<std::string, BankAccount> accounts_;
};

#endif
