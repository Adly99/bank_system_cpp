#include "BankAccount.hpp"

#include <chrono>
#include <cctype>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace {

/**
 * @brief Formats a numeric amount with two decimal places.
 * @param amount Monetary amount to format.
 * @return Amount converted to a fixed two-decimal string.
 */
std::string formatAmount(double amount) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << amount;
    return stream.str();
}

/**
 * @brief Builds a local timestamp for transaction history entries.
 * @return Timestamp text formatted as `YYYY-MM-DD HH:MM:SS`.
 *
 * @details
 * The project stores history as strings rather than structured records, so the
 * timestamp is injected directly into each entry when the event occurs.
 */
std::string buildTimestamp() {
    const std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    const std::time_t currentTime = std::chrono::system_clock::to_time_t(now);

    std::tm localTime = {};
#if defined(_WIN32)
    localtime_s(&localTime, &currentTime);
#else
    localtime_r(&currentTime, &localTime);
#endif

    char buffer[20] = {};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &localTime);
    return std::string(buffer);
}

/**
 * @brief Converts the activity flag of an account to display text.
 * @param active Activity state to convert.
 * @return `"Active"` when the account is open, otherwise `"Closed"`.
 */
std::string activityToString(bool active) {
    return active ? "Active" : "Closed";
}

/**
 * @brief Produces a lower-case copy of a string.
 * @param text Source text to normalize.
 * @return Lower-case version of the input text.
 */
std::string toLowerCopy(const std::string& text) {
    std::string normalized = text;
    for (std::size_t index = 0; index < normalized.size(); ++index) {
        normalized[index] = static_cast<char>(std::tolower(static_cast<unsigned char>(normalized[index])));
    }
    return normalized;
}

}  // namespace

/**
 * @brief Converts an account type value to a user-friendly label.
 * @param accountType Account type value to convert.
 * @return A display string such as `"Checking"` or `"Savings"`.
 */
std::string accountTypeToString(AccountType accountType) {
    switch (accountType) {
    case AccountType::Checking:
        return "Checking";
    case AccountType::Savings:
        return "Savings";
    }

    return "Unknown";
}

/**
 * @brief Converts a user-facing text label into an account type.
 * @param text Source text such as `"checking"` or `"savings"`.
 * @param accountType Output account type written on success.
 * @return `true` when the text was recognized, otherwise `false`.
 */
bool accountTypeFromString(const std::string& text, AccountType& accountType) {
    const std::string normalized = toLowerCopy(text);

    if (normalized == "checking") {
        accountType = AccountType::Checking;
        return true;
    }

    if (normalized == "savings") {
        accountType = AccountType::Savings;
        return true;
    }

    return false;
}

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
BankAccount::BankAccount(const std::string& accountNumber,
                         const std::string& ownerName,
                         AccountType accountType,
                         double openingBalance)
    : accountNumber_(accountNumber),
      ownerName_(ownerName),
      accountType_(accountType),
      active_(true),
      balance_(openingBalance) {
    addHistoryEntry("Account opened [" + accountTypeToString(accountType_) + "] with balance: $" +
                    formatAmount(openingBalance));
}

/**
 * @brief Returns the unique account number.
 * @return Read-only reference to the account identifier.
 */
const std::string& BankAccount::getAccountNumber() const {
    return accountNumber_;
}

/**
 * @brief Returns the owner name.
 * @return Read-only reference to the account owner name.
 */
const std::string& BankAccount::getOwnerName() const {
    return ownerName_;
}

/**
 * @brief Returns the category of the account.
 * @return The current account type.
 */
AccountType BankAccount::getAccountType() const {
    return accountType_;
}

/**
 * @brief Reports whether the account is active.
 * @return `true` when normal operations are allowed, otherwise `false`.
 *
 * @details
 * A closed account remains stored in the bank records for inspection, but it
 * no longer accepts deposits, withdrawals, fees, or interest.
 */
bool BankAccount::isActive() const {
    return active_;
}

/**
 * @brief Returns the current balance.
 * @return The available account balance.
 */
double BankAccount::getBalance() const {
    return balance_;
}

/**
 * @brief Returns the number of stored history entries.
 * @return Total count of recorded account events.
 */
std::size_t BankAccount::getTransactionCount() const {
    return transactionHistory_.size();
}

/**
 * @brief Checks whether a withdrawal-like operation can be completed.
 * @param amount Amount to test against the current state.
 * @return `true` when the account is active and has enough balance.
 *
 * @details
 * This helper is used by withdrawals, fees, and transfer logic to keep
 * validation rules consistent across operations.
 */
bool BankAccount::canWithdraw(double amount) const {
    return active_ && amount > 0.0 && amount <= balance_;
}

/**
 * @brief Deposits money into the account.
 * @param amount Amount to deposit.
 * @param note Description saved in the transaction history.
 * @return `true` when the deposit succeeds, otherwise `false`.
 *
 * @pre `amount` must be greater than zero.
 * @post On success, the balance is increased and a history entry is stored.
 */
bool BankAccount::deposit(double amount, const std::string& note) {
    if (!active_ || amount <= 0.0) {
        return false;
    }

    balance_ += amount;
    addHistoryEntry(note + ": +$" + formatAmount(amount));
    return true;
}

/**
 * @brief Withdraws money from the account.
 * @param amount Amount to withdraw.
 * @param note Description saved in the transaction history.
 * @return `true` when the withdrawal succeeds, otherwise `false`.
 *
 * @pre `amount` must be greater than zero and less than or equal to the balance.
 * @post On success, the balance is reduced and a history entry is stored.
 */
bool BankAccount::withdraw(double amount, const std::string& note) {
    if (!canWithdraw(amount)) {
        return false;
    }

    balance_ -= amount;
    addHistoryEntry(note + ": -$" + formatAmount(amount));
    return true;
}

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
bool BankAccount::applyInterest(double ratePercent, const std::string& note) {
    if (!active_ || accountType_ != AccountType::Savings || ratePercent <= 0.0 || balance_ <= 0.0) {
        return false;
    }

    const double interestAmount = balance_ * ratePercent / 100.0;
    balance_ += interestAmount;

    addHistoryEntry(note + " (" + formatAmount(ratePercent) + "%): +$" + formatAmount(interestAmount));
    return true;
}

/**
 * @brief Charges a fee to the account.
 * @param amount Fee amount to withdraw.
 * @param note Description saved in the transaction history.
 * @return `true` when the fee charge succeeds, otherwise `false`.
 */
bool BankAccount::chargeFee(double amount, const std::string& note) {
    return withdraw(amount, note);
}

/**
 * @brief Closes the account when the balance is zero.
 * @return `true` when the account is closed, otherwise `false`.
 *
 * @details
 * Closing preserves the transaction history for reporting purposes. The
 * method refuses to close the account while a non-zero balance remains.
 */
bool BankAccount::closeAccount() {
    if (!active_ || std::fabs(balance_) > 1e-9) {
        return false;
    }

    active_ = false;
    addHistoryEntry("Account closed");
    return true;
}

/**
 * @brief Builds a one-line summary describing the account.
 * @return Formatted summary text suitable for console output.
 */
std::string BankAccount::getSummaryLine() const {
    return accountNumber_ + " | " + ownerName_ + " | " + accountTypeToString(accountType_) + " | " +
           activityToString(active_) + " | $" + formatAmount(balance_);
}

/**
 * @brief Appends a custom message to the transaction history.
 * @param entry History entry text to store.
 *
 * @post The history contains the new entry at the end of the list.
 */
void BankAccount::addHistoryEntry(const std::string& entry) {
    transactionHistory_.push_back("[" + buildTimestamp() + "] " + entry);
}

/**
 * @brief Returns the transaction history.
 * @return Read-only access to the stored history entries.
 */
const std::vector<std::string>& BankAccount::getTransactionHistory() const {
    return transactionHistory_;
}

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
void BankAccount::restoreState(double balance, bool active, const std::vector<std::string>& history) {
    balance_ = balance;
    active_ = active;
    transactionHistory_ = history;
}
