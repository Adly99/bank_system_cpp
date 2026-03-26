#include "Bank.hpp"
#include "BankReport.hpp"
#include "BankStorage.hpp"

#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

/**
 * @brief Formats a monetary value for console output.
 * @param amount Amount to convert.
 * @return Fixed-point string with two decimal places.
 */
std::string formatMoney(double amount) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << amount;
    return stream.str();
}

/**
 * @brief Prints the main menu.
 *
 * @details
 * The menu is intentionally text-based so the project can be compiled and run
 * without third-party GUI dependencies.
 */
void printMenu() {
    std::cout << "\n=== Bank System Menu ===\n"
              << "1. Create account\n"
              << "2. Deposit money\n"
              << "3. Withdraw money\n"
              << "4. Transfer money\n"
              << "5. Apply savings interest\n"
              << "6. Charge monthly fee\n"
              << "7. Show account details\n"
              << "8. List all accounts\n"
              << "9. Search accounts by owner\n"
              << "10. Show bank summary\n"
              << "11. Close account\n"
              << "12. Save bank snapshot\n"
              << "13. Load bank snapshot\n"
              << "14. Export summary report\n"
              << "15. Export account statement\n"
              << "16. Export accounts CSV\n"
              << "0. Exit\n"
              << "Select an option: ";
}

/**
 * @brief Reads a full line of text from the console.
 * @param prompt Text displayed before reading the input.
 * @return The entered line, which can be empty.
 */
std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

/**
 * @brief Reads a valid floating-point amount from the console.
 * @param prompt Text displayed before reading the amount.
 * @return Parsed numeric amount.
 *
 * @details
 * The function keeps asking until the user enters a clean numeric value with
 * no trailing text.
 */
double readAmount(const std::string& prompt) {
    while (true) {
        const std::string rawValue = readLine(prompt);
        std::stringstream parser(rawValue);

        double amount = 0.0;
        char trailingCharacter = '\0';
        if (parser >> amount && !(parser >> trailingCharacter)) {
            return amount;
        }

        std::cout << "Invalid amount. Please enter a numeric value.\n";
    }
}

/**
 * @brief Reads the account type for a new account.
 * @return Selected account type.
 */
AccountType readAccountType() {
    while (true) {
        const std::string choice = readLine("Select account type (1 = Checking, 2 = Savings): ");
        if (choice == "1") {
            return AccountType::Checking;
        }

        if (choice == "2") {
            return AccountType::Savings;
        }

        std::cout << "Invalid selection. Please choose 1 or 2.\n";
    }
}

/**
 * @brief Handles the create-account menu action.
 * @param bank Bank instance that owns the accounts.
 */
void createAccountFlow(Bank& bank) {
    const std::string accountNumber = readLine("Enter account number: ");
    const std::string ownerName = readLine("Enter owner name: ");
    const AccountType accountType = readAccountType();
    const double initialDeposit = readAmount("Enter initial deposit: ");

    if (bank.createAccount(accountNumber, ownerName, accountType, initialDeposit)) {
        std::cout << "Account created successfully.\n";
    } else {
        std::cout << "Unable to create account. Check the input values and account number uniqueness.\n";
    }
}

/**
 * @brief Handles the deposit menu action.
 * @param bank Bank instance that owns the accounts.
 */
void depositFlow(Bank& bank) {
    const std::string accountNumber = readLine("Enter account number: ");
    const double amount = readAmount("Enter deposit amount: ");

    if (bank.deposit(accountNumber, amount)) {
        std::cout << "Deposit completed successfully.\n";
    } else {
        std::cout << "Deposit failed. Ensure the account exists, is active, and the amount is positive.\n";
    }
}

/**
 * @brief Handles the withdraw menu action.
 * @param bank Bank instance that owns the accounts.
 */
void withdrawFlow(Bank& bank) {
    const std::string accountNumber = readLine("Enter account number: ");
    const double amount = readAmount("Enter withdrawal amount: ");

    if (bank.withdraw(accountNumber, amount)) {
        std::cout << "Withdrawal completed successfully.\n";
    } else {
        std::cout << "Withdrawal failed. Check the account number, amount, balance, and account status.\n";
    }
}

/**
 * @brief Handles the transfer menu action.
 * @param bank Bank instance that owns the accounts.
 */
void transferFlow(Bank& bank) {
    const std::string fromAccount = readLine("Enter source account number: ");
    const std::string toAccount = readLine("Enter destination account number: ");
    const double amount = readAmount("Enter transfer amount: ");

    if (bank.transfer(fromAccount, toAccount, amount)) {
        std::cout << "Transfer completed successfully.\n";
    } else {
        std::cout << "Transfer failed. Check both account numbers, amount, and source balance.\n";
    }
}

/**
 * @brief Handles the interest-credit menu action.
 * @param bank Bank instance that owns the accounts.
 */
void applyInterestFlow(Bank& bank) {
    const std::string accountNumber = readLine("Enter savings account number: ");
    const double ratePercent = readAmount("Enter interest rate (%): ");

    if (bank.applyInterest(accountNumber, ratePercent)) {
        std::cout << "Interest applied successfully.\n";
    } else {
        std::cout << "Interest application failed. Use an active savings account with a positive balance and rate.\n";
    }
}

/**
 * @brief Handles the fee-charge menu action.
 * @param bank Bank instance that owns the accounts.
 */
void chargeFeeFlow(Bank& bank) {
    const std::string accountNumber = readLine("Enter account number: ");
    const double amount = readAmount("Enter fee amount: ");

    if (bank.chargeFee(accountNumber, amount)) {
        std::cout << "Fee charged successfully.\n";
    } else {
        std::cout << "Fee charge failed. Check the account number, balance, and account status.\n";
    }
}

/**
 * @brief Displays details and history for a selected account.
 * @param bank Bank instance that owns the accounts.
 */
void showAccountFlow(Bank& bank) {
    const std::string accountNumber = readLine("Enter account number: ");
    const BankAccount* account = bank.findAccount(accountNumber);

    if (account == nullptr) {
        std::cout << "Account not found.\n";
        return;
    }

    std::cout << "\nAccount Number    : " << account->getAccountNumber() << '\n'
              << "Owner Name        : " << account->getOwnerName() << '\n'
              << "Account Type      : " << accountTypeToString(account->getAccountType()) << '\n'
              << "Status            : " << (account->isActive() ? "Active" : "Closed") << '\n'
              << "Balance           : $" << formatMoney(account->getBalance()) << '\n'
              << "Transaction Count : " << account->getTransactionCount() << '\n'
              << "History:\n";

    const std::vector<std::string>& history = account->getTransactionHistory();
    for (std::size_t index = 0; index < history.size(); ++index) {
        std::cout << "  " << (index + 1U) << ". " << history[index] << '\n';
    }
}

/**
 * @brief Displays a summary of all stored accounts.
 * @param bank Bank instance that owns the accounts.
 */
void listAccountsFlow(const Bank& bank) {
    const std::map<std::string, BankAccount>& accounts = bank.getAccounts();

    if (accounts.empty()) {
        std::cout << "No accounts available.\n";
        return;
    }

    std::cout << "\nStored accounts:\n";
    for (std::map<std::string, BankAccount>::const_iterator iterator = accounts.begin(); iterator != accounts.end();
         ++iterator) {
        std::cout << "  - " << iterator->second.getSummaryLine() << '\n';
    }
}

/**
 * @brief Searches and prints accounts that match an owner name fragment.
 * @param bank Bank instance that owns the accounts.
 */
void searchAccountsByOwnerFlow(const Bank& bank) {
    const std::string ownerQuery = readLine("Enter full or partial owner name: ");
    const std::vector<const BankAccount*> matches = bank.findAccountsByOwner(ownerQuery);

    if (matches.empty()) {
        std::cout << "No accounts matched that owner search.\n";
        return;
    }

    std::cout << "\nMatching accounts:\n";
    for (std::size_t index = 0; index < matches.size(); ++index) {
        std::cout << "  - " << matches[index]->getSummaryLine() << '\n';
    }
}

/**
 * @brief Displays aggregate statistics for the bank.
 * @param bank Bank instance that owns the accounts.
 */
void showBankSummaryFlow(const Bank& bank) {
    const std::size_t totalAccounts = bank.getTotalAccountCount();
    const std::size_t activeAccounts = bank.getActiveAccountCount();
    const std::size_t closedAccounts = totalAccounts - activeAccounts;
    const double totalBalance = bank.getTotalBankBalance();
    const double averageBalance = totalAccounts == 0U ? 0.0 : totalBalance / static_cast<double>(totalAccounts);

    std::cout << "\n=== Bank Summary ===\n"
              << "Total accounts       : " << totalAccounts << '\n'
              << "Active accounts      : " << activeAccounts << '\n'
              << "Closed accounts      : " << closedAccounts << '\n'
              << "Checking accounts    : " << bank.getAccountCountByType(AccountType::Checking) << '\n'
              << "Savings accounts     : " << bank.getAccountCountByType(AccountType::Savings) << '\n'
              << "Total bank balance   : $" << formatMoney(totalBalance) << '\n'
              << "Average balance      : $" << formatMoney(averageBalance) << '\n'
              << "Total transactions   : " << bank.getTotalTransactionCount() << '\n';
}

/**
 * @brief Handles the account-closing menu action.
 * @param bank Bank instance that owns the accounts.
 */
void closeAccountFlow(Bank& bank) {
    const std::string accountNumber = readLine("Enter account number to close: ");

    if (bank.closeAccount(accountNumber)) {
        std::cout << "Account closed successfully.\n";
    } else {
        std::cout << "Account could not be closed. Ensure it exists, is active, and has a zero balance.\n";
    }
}

/**
 * @brief Saves the current bank state to a snapshot file.
 * @param bank Bank instance that owns the accounts.
 */
void saveSnapshotFlow(const Bank& bank) {
    const std::string filePath = readLine("Enter snapshot file path: ");

    if (BankStorage::saveToFile(bank, filePath)) {
        std::cout << "Bank snapshot saved successfully.\n";
    } else {
        std::cout << "Unable to save the bank snapshot.\n";
    }
}

/**
 * @brief Loads bank state from a snapshot file.
 * @param bank Bank instance that owns the accounts.
 */
void loadSnapshotFlow(Bank& bank) {
    const std::string filePath = readLine("Enter snapshot file path: ");

    if (BankStorage::loadFromFile(bank, filePath)) {
        std::cout << "Bank snapshot loaded successfully.\n";
    } else {
        std::cout << "Unable to load the bank snapshot. Check the file path and file format.\n";
    }
}

/**
 * @brief Exports a text summary report for the bank.
 * @param bank Bank instance that owns the accounts.
 */
void exportReportFlow(const Bank& bank) {
    const std::string filePath = readLine("Enter report file path: ");

    if (BankReport::exportSummaryReport(bank, filePath)) {
        std::cout << "Summary report exported successfully.\n";
    } else {
        std::cout << "Unable to export the summary report.\n";
    }
}

/**
 * @brief Exports a detailed statement for one selected account.
 * @param bank Bank instance that owns the accounts.
 */
void exportAccountStatementFlow(const Bank& bank) {
    const std::string accountNumber = readLine("Enter account number: ");
    const std::string filePath = readLine("Enter statement file path: ");

    if (BankReport::exportAccountStatement(bank, accountNumber, filePath)) {
        std::cout << "Account statement exported successfully.\n";
    } else {
        std::cout << "Unable to export the account statement. Check the account number and file path.\n";
    }
}

/**
 * @brief Exports the bank account list as CSV.
 * @param bank Bank instance that owns the accounts.
 */
void exportAccountsCsvFlow(const Bank& bank) {
    const std::string filePath = readLine("Enter CSV file path: ");

    if (BankReport::exportAccountsCsv(bank, filePath)) {
        std::cout << "Accounts CSV exported successfully.\n";
    } else {
        std::cout << "Unable to export the accounts CSV.\n";
    }
}

}  // namespace

/**
 * @brief Entry point for the console bank system application.
 * @return Zero when the program exits normally.
 *
 * @details
 * The application intentionally uses a loop-driven menu so each bank feature
 * can be demonstrated interactively from a terminal session.
 */
int main() {
    Bank bank;

    while (true) {
        printMenu();

        std::string choice;
        if (!std::getline(std::cin, choice)) {
            std::cout << "Input stream closed. Exiting the bank system.\n";
            return 0;
        }

        if (choice == "1") {
            createAccountFlow(bank);
        } else if (choice == "2") {
            depositFlow(bank);
        } else if (choice == "3") {
            withdrawFlow(bank);
        } else if (choice == "4") {
            transferFlow(bank);
        } else if (choice == "5") {
            applyInterestFlow(bank);
        } else if (choice == "6") {
            chargeFeeFlow(bank);
        } else if (choice == "7") {
            showAccountFlow(bank);
        } else if (choice == "8") {
            listAccountsFlow(bank);
        } else if (choice == "9") {
            searchAccountsByOwnerFlow(bank);
        } else if (choice == "10") {
            showBankSummaryFlow(bank);
        } else if (choice == "11") {
            closeAccountFlow(bank);
        } else if (choice == "12") {
            saveSnapshotFlow(bank);
        } else if (choice == "13") {
            loadSnapshotFlow(bank);
        } else if (choice == "14") {
            exportReportFlow(bank);
        } else if (choice == "15") {
            exportAccountStatementFlow(bank);
        } else if (choice == "16") {
            exportAccountsCsvFlow(bank);
        } else if (choice == "0") {
            std::cout << "Exiting the bank system.\n";
            return 0;
        } else {
            std::cout << "Invalid option. Please choose a valid menu item.\n";
        }
    }
}
