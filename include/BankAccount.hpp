#ifndef BANK_ACCOUNT_HPP
#define BANK_ACCOUNT_HPP

#include <cstddef>
#include <string>
#include <vector>

/**
 * @enum AccountType
 * @brief Describes the business category of a bank account.
 *
 * @details
 * The sample project uses account type to decide which features are available.
 * For example, savings accounts can receive interest credits, while both
 * checking and savings accounts can receive deposits, withdrawals, and fees.
 */
enum class AccountType {
    Checking,
    Savings
};

/**
 * @brief Converts an account type value to a user-friendly label.
 * @param accountType Account type value to convert.
 * @return A display string such as `"Checking"` or `"Savings"`.
 */
std::string accountTypeToString(AccountType accountType);

/**
 * @brief Converts a user-facing text label into an account type.
 * @param text Source text such as `"checking"` or `"savings"`.
 * @param accountType Output account type written on success.
 * @return `true` when the text was recognized, otherwise `false`.
 */
bool accountTypeFromString(const std::string& text, AccountType& accountType);

/**
 * @class BankAccount
 * @brief Represents a single bank account, its state, and its transaction history.
 *
 * @details
 * A bank account stores identification data, the current balance, the account
 * category, and a textual audit trail describing all successful operations.
 * New runtime history entries are timestamped automatically so statement and
 * audit exports are easier to read. Closed accounts remain available for
 * viewing, but they reject new balance-changing operations.
 */
class BankAccount {
public:
    /**
     * @brief Constructs a bank account with identity, type, and opening balance.
     * @param accountNumber Unique account identifier used by the bank.
     * @param ownerName Name of the account owner.
     * @param accountType Category of account to create.
     * @param openingBalance Starting balance for the account.
     *
     * @pre `openingBalance` should be greater than or equal to zero.
     * @post The transaction history contains an opening entry.
     */
    BankAccount(const std::string& accountNumber,
                const std::string& ownerName,
                AccountType accountType,
                double openingBalance);

    /**
     * @brief Returns the unique account number.
     * @return Read-only reference to the account identifier.
     */
    const std::string& getAccountNumber() const;

    /**
     * @brief Returns the owner name.
     * @return Read-only reference to the account owner name.
     */
    const std::string& getOwnerName() const;

    /**
     * @brief Returns the category of the account.
     * @return The current account type.
     */
    AccountType getAccountType() const;

    /**
     * @brief Reports whether the account is active.
     * @return `true` when normal operations are allowed, otherwise `false`.
     *
     * @details
     * A closed account remains stored in the bank records for inspection, but it
     * no longer accepts deposits, withdrawals, fees, or interest.
     */
    bool isActive() const;

    /**
     * @brief Returns the current balance.
     * @return The available account balance.
     */
    double getBalance() const;

    /**
     * @brief Returns the number of stored history entries.
     * @return Total count of recorded account events.
     */
    std::size_t getTransactionCount() const;

    /**
     * @brief Checks whether a withdrawal-like operation can be completed.
     * @param amount Amount to test against the current state.
     * @return `true` when the account is active and has enough balance.
     *
     * @details
     * This helper is used by withdrawals, fees, and transfer logic to keep
     * validation rules consistent across operations.
     */
    bool canWithdraw(double amount) const;

    /**
     * @brief Deposits money into the account.
     * @param amount Amount to deposit.
     * @param note Description saved in the transaction history.
     * @return `true` when the deposit succeeds, otherwise `false`.
     *
     * @pre `amount` must be greater than zero.
     * @post On success, the balance is increased and a history entry is stored.
     */
    bool deposit(double amount, const std::string& note = "Cash deposit");

    /**
     * @brief Withdraws money from the account.
     * @param amount Amount to withdraw.
     * @param note Description saved in the transaction history.
     * @return `true` when the withdrawal succeeds, otherwise `false`.
     *
     * @pre `amount` must be greater than zero and less than or equal to the balance.
     * @post On success, the balance is reduced and a history entry is stored.
     */
    bool withdraw(double amount, const std::string& note = "Cash withdrawal");

    /**
     * @brief Applies an interest credit to the account.
     * @param ratePercent Percentage rate to apply to the current balance.
     * @param note Description saved in the transaction history.
     * @return `true` when the interest credit succeeds, otherwise `false`.
     *
     * @details
     * The sample project uses this function for savings accounts. The credited
     * amount is computed as `balance * ratePercent / 100`.
     */
    bool applyInterest(double ratePercent, const std::string& note = "Interest credit");

    /**
     * @brief Charges a fee to the account.
     * @param amount Fee amount to withdraw.
     * @param note Description saved in the transaction history.
     * @return `true` when the fee charge succeeds, otherwise `false`.
     */
    bool chargeFee(double amount, const std::string& note = "Service fee");

    /**
     * @brief Closes the account when the balance is zero.
     * @return `true` when the account is closed, otherwise `false`.
     *
     * @details
     * Closing preserves the transaction history for reporting purposes. The
     * method refuses to close the account while a non-zero balance remains.
     */
    bool closeAccount();

    /**
     * @brief Builds a one-line summary describing the account.
     * @return Formatted summary text suitable for console output.
     */
    std::string getSummaryLine() const;

    /**
     * @brief Appends a custom message to the transaction history.
     * @param entry History entry text to store.
     *
     * @details
     * Runtime entries receive a timestamp prefix before they are stored. This
     * makes console output, saved snapshots, and exported statements easier to
     * audit without requiring a separate transaction object model.
     *
     * @post The history contains the new entry at the end of the list.
     */
    void addHistoryEntry(const std::string& entry);

    /**
     * @brief Returns the transaction history.
     * @return Read-only access to the stored history entries.
     */
    const std::vector<std::string>& getTransactionHistory() const;

    /**
     * @brief Restores persisted account state.
     * @param balance Persisted balance value.
     * @param active Persisted active flag.
     * @param history Persisted transaction history entries.
     *
     * @details
     * This helper is intended for storage and import features. It overwrites
     * the current runtime state with previously serialized values.
     */
    void restoreState(double balance, bool active, const std::vector<std::string>& history);

private:
    std::string accountNumber_;
    std::string ownerName_;
    AccountType accountType_;
    bool active_;
    double balance_;
    std::vector<std::string> transactionHistory_;
};

#endif
