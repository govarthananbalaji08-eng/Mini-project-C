// Bank-account program reads a random-access file sequentially,
// updates data already written to the file, creates new data to
// be placed in the file, and deletes data previously in the file.
//
// UPDATED VERSION – Mini Project
// New features added:
//   5  - List ALL account information
//   6  - Search account by last name
//   7  - Deposit amount to account
//   8  - Withdraw amount from account
//   9  - View transaction history (saved in transactions.txt)
//
// All new operations are logged to transactions.txt automatically.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_ACCOUNTS 100
#define DATA_FILE "credit.dat"
#define SEED_FILE "clients.dat"

// ── clientData structure ───────────────────────────────────────────────────
struct clientData
{
    unsigned int acctNum;   // account number
    char lastName[15];      // account last name
    char firstName[10];     // account first name
    double balance;         // account balance
};

// ── prototypes ─────────────────────────────────────────────────────────────
unsigned int enterChoice(void);
void textFile(FILE *readPtr);
void updateRecord(FILE *fPtr);
void newRecord(FILE *fPtr);
void deleteRecord(FILE *fPtr);

// ── NEW feature prototypes ─────────────────────────────────────────────────
void listAllAccounts(FILE *fPtr);
void searchByLastName(FILE *fPtr);
void depositAmount(FILE *fPtr);
void withdrawAmount(FILE *fPtr);
void viewTransactionHistory(void);
void logTransaction(const char *type, unsigned int acctNum,
                    const char *name, double amount, double balance);
int isValidRecord(const struct clientData *c);
FILE *openDataFile(const char *programName);
int ensureDataFile(FILE *fPtr);
int seedDataFile(FILE *destPtr, const char *seedFileName);
int initializeBlankDataFile(FILE *fPtr);

// ═══════════════════════════════════════════════════════════════════════════
int main(int argc, char *argv[])
{
    FILE *cfPtr;            // credit.dat file pointer
    unsigned int choice;    // user's choice

    (void)argc;
    if ((cfPtr = openDataFile(argv[0])) == NULL)
    {
        fprintf(stderr, "%s: File could not be opened.\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    while ((choice = enterChoice()) != 11)
    {
        switch (choice)
        {
        case 1:  textFile(cfPtr);          break;
        case 2:  updateRecord(cfPtr);      break;
        case 3:  newRecord(cfPtr);         break;
        case 4:  deleteRecord(cfPtr);      break;
        case 5:  listAllAccounts(cfPtr);   break;  // NEW
        case 6:  searchByLastName(cfPtr);  break;  // NEW
        case 7:  depositAmount(cfPtr);     break;  // NEW
        case 8:  withdrawAmount(cfPtr);    break;  // NEW
        case 9:  viewTransactionHistory(); break;  // NEW
        default:
            puts("Incorrect choice");
            break;
        }
    }

    fclose(cfPtr);
    return 0;
}

FILE *openDataFile(const char *programName)
{
    FILE *cfPtr = fopen(DATA_FILE, "rb+");

    if (cfPtr == NULL)
    {
        cfPtr = fopen(DATA_FILE, "wb+");
        if (cfPtr == NULL)
        {
            return NULL;
        }
    }

    if (!ensureDataFile(cfPtr))
    {
        fprintf(stderr, "%s: Failed to initialize %s.\n", programName, DATA_FILE);
        fclose(cfPtr);
        return NULL;
    }

    return cfPtr;
}

int ensureDataFile(FILE *fPtr)
{
    long actualSize;
    long expectedSize = (long)(MAX_ACCOUNTS * sizeof(struct clientData));

    if (fseek(fPtr, 0L, SEEK_END) != 0)
    {
        return 0;
    }

    actualSize = ftell(fPtr);
    if (actualSize < 0)
    {
        return 0;
    }

    if (actualSize == expectedSize)
    {
        rewind(fPtr);
        return 1;
    }

    if (seedDataFile(fPtr, SEED_FILE))
    {
        rewind(fPtr);
        return 1;
    }

    return initializeBlankDataFile(fPtr);
}

int seedDataFile(FILE *destPtr, const char *seedFileName)
{
    FILE *seedPtr = fopen(seedFileName, "rb");
    struct clientData client = {0, "", "", 0.0};
    size_t recordsRead;
    int slot;

    if (seedPtr == NULL)
    {
        return 0;
    }

    if (initializeBlankDataFile(destPtr) == 0)
    {
        fclose(seedPtr);
        return 0;
    }

    for (slot = 0; slot < MAX_ACCOUNTS; ++slot)
    {
        recordsRead = fread(&client, sizeof(struct clientData), 1, seedPtr);
        if (recordsRead != 1)
        {
            break;
        }

        if (client.acctNum >= 1 && client.acctNum <= MAX_ACCOUNTS)
        {
            fseek(destPtr, (long)(client.acctNum - 1) * sizeof(struct clientData), SEEK_SET);
            fwrite(&client, sizeof(struct clientData), 1, destPtr);
        }
    }

    fclose(seedPtr);
    fflush(destPtr);
    rewind(destPtr);
    return 1;
}

int initializeBlankDataFile(FILE *fPtr)
{
    struct clientData blankClient = {0, "", "", 0.0};
    int slot;

    rewind(fPtr);

    for (slot = 0; slot < MAX_ACCOUNTS; ++slot)
    {
        if (fwrite(&blankClient, sizeof(struct clientData), 1, fPtr) != 1)
        {
            return 0;
        }
    }

    fflush(fPtr);
    rewind(fPtr);
    return 1;
}

// ── 1. Create formatted text file ─────────────────────────────────────────
void textFile(FILE *readPtr)
{
    FILE *writePtr;
    int result;
    struct clientData client = {0, "", "", 0.0};
    int count = 0;

    if ((writePtr = fopen("accounts.txt", "w")) == NULL)
    {
        puts("File could not be opened.");
        return;
    }

    rewind(readPtr);
    fprintf(writePtr, "%-6s%-16s%-11s%10s\n", "Acct", "Last Name", "First Name", "Balance");
    fprintf(writePtr, "----------------------------------------------\n");

    while ((result = fread(&client, sizeof(struct clientData), 1, readPtr)) == 1)
    {
        if (isValidRecord(&client))
        {
            fprintf(writePtr, "%-6u%-16s%-11s%10.2f\n",
                    client.acctNum, client.lastName,
                    client.firstName, client.balance);
            count++;
        }
    }

    fprintf(writePtr, "----------------------------------------------\n");
    fprintf(writePtr, "Total accounts: %d\n", count);
    fclose(writePtr);
    printf("accounts.txt created successfully with %d record(s).\n", count);
}

// ── 2. Update balance ──────────────────────────────────────────────────────
void updateRecord(FILE *fPtr)
{
    unsigned int account;
    double transaction;
    struct clientData client = {0, "", "", 0.0};

    printf("%s", "Enter account to update ( 1 - 100 ): ");
    scanf("%u", &account);

    if (account < 1 || account > MAX_ACCOUNTS)
    {
        printf("Invalid account number. Must be 1-100.\n");
        return;
    }

    fseek(fPtr, (account - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum == 0)
    {
        printf("Account #%u has no information.\n", account);
        return;
    }

    printf("%-6u%-16s%-11s%10.2f\n\n",
           client.acctNum, client.lastName, client.firstName, client.balance);
    printf("%s", "Enter charge ( + ) or payment ( - ): ");
    scanf("%lf", &transaction);

    client.balance += transaction;

    printf("%-6u%-16s%-11s%10.2f\n",
           client.acctNum, client.lastName, client.firstName, client.balance);

    fseek(fPtr, -sizeof(struct clientData), SEEK_CUR);
    fwrite(&client, sizeof(struct clientData), 1, fPtr);

    // Log it
    char name[26];
    snprintf(name, sizeof(name), "%s %s", client.firstName, client.lastName);
    logTransaction("UPDATE", client.acctNum, name, transaction, client.balance);
}

// ── 3. Add new record ──────────────────────────────────────────────────────
void newRecord(FILE *fPtr)
{
    struct clientData client = {0, "", "", 0.0};
    unsigned int accountNum;

    printf("%s", "Enter new account number ( 1 - 100 ): ");
    scanf("%u", &accountNum);

    if (accountNum < 1 || accountNum > MAX_ACCOUNTS)
    {
        printf("Invalid account number. Must be 1-100.\n");
        return;
    }

    fseek(fPtr, (accountNum - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum != 0)
    {
        printf("Account #%u already contains information.\n", client.acctNum);
        return;
    }

    printf("%s", "Enter lastname, firstname, balance\n? ");
    scanf("%14s%9s%lf", client.lastName, client.firstName, &client.balance);

    client.acctNum = accountNum;
    fseek(fPtr, (client.acctNum - 1) * sizeof(struct clientData), SEEK_SET);
    fwrite(&client, sizeof(struct clientData), 1, fPtr);

    printf("Account #%u created for %s %s with balance %.2f\n",
           client.acctNum, client.firstName, client.lastName, client.balance);

    // Log it
    char name[26];
    snprintf(name, sizeof(name), "%s %s", client.firstName, client.lastName);
    logTransaction("NEW_ACCOUNT", client.acctNum, name, client.balance, client.balance);
}

// ── 4. Delete record ───────────────────────────────────────────────────────
void deleteRecord(FILE *fPtr)
{
    struct clientData client;
    struct clientData blankClient = {0, "", "", 0};
    unsigned int accountNum;

    printf("%s", "Enter account number to delete ( 1 - 100 ): ");
    scanf("%u", &accountNum);

    if (accountNum < 1 || accountNum > MAX_ACCOUNTS)
    {
        printf("Invalid account number. Must be 1-100.\n");
        return;
    }

    fseek(fPtr, (accountNum - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum == 0)
    {
        printf("Account %u does not exist.\n", accountNum);
        return;
    }

    char name[26];
    snprintf(name, sizeof(name), "%s %s", client.firstName, client.lastName);

    fseek(fPtr, (accountNum - 1) * sizeof(struct clientData), SEEK_SET);
    fwrite(&blankClient, sizeof(struct clientData), 1, fPtr);

    printf("Account #%u (%s) deleted successfully.\n", accountNum, name);
    logTransaction("DELETE", accountNum, name, 0.0, 0.0);
}

// ── Helper: validate a record is not corrupt ──────────────────────────────
int isValidRecord(const struct clientData *c)
{
    if (c->acctNum == 0 || c->acctNum > MAX_ACCOUNTS) return 0;
    if (c->lastName[0] == '\0' || !isalpha((unsigned char)c->lastName[0])) return 0;
    return 1;
}

// ── 5. NEW: List ALL accounts ──────────────────────────────────────────────
void listAllAccounts(FILE *fPtr)
{
    struct clientData client = {0, "", "", 0.0};
    int result;
    int count = 0;
    double total = 0.0;

    rewind(fPtr);
    printf("\n%-6s%-16s%-11s%10s\n", "Acct", "Last Name", "First Name", "Balance");
    printf("----------------------------------------------\n");

    while ((result = fread(&client, sizeof(struct clientData), 1, fPtr)) == 1)
    {
        if (isValidRecord(&client))
        {
            printf("%-6u%-16s%-11s%10.2f\n",
                   client.acctNum, client.lastName,
                   client.firstName, client.balance);
            total += client.balance;
            count++;
        }
    }

    if (count == 0)
    {
        printf("No accounts found.\n");
    }
    else
    {
        printf("----------------------------------------------\n");
        printf("Total accounts : %d\n", count);
        printf("Total balance  : %.2f\n", total);
    }
}

// ── 6. NEW: Search by last name ────────────────────────────────────────────
void searchByLastName(FILE *fPtr)
{
    char searchName[15];
    struct clientData client = {0, "", "", 0.0};
    int result;
    int found = 0;

    printf("Enter last name to search: ");
    scanf("%14s", searchName);

    rewind(fPtr);
    printf("\n%-6s%-16s%-11s%10s\n", "Acct", "Last Name", "First Name", "Balance");
    printf("----------------------------------------------\n");

    while ((result = fread(&client, sizeof(struct clientData), 1, fPtr)) == 1)
    {
        if (isValidRecord(&client))
        {
            // Case-insensitive comparison
            char lowerClient[15], lowerSearch[15];
            int i;
            for (i = 0; client.lastName[i] && i < 14; i++)
                lowerClient[i] = (client.lastName[i] >= 'A' && client.lastName[i] <= 'Z')
                                 ? client.lastName[i] + 32 : client.lastName[i];
            lowerClient[i] = '\0';

            for (i = 0; searchName[i] && i < 14; i++)
                lowerSearch[i] = (searchName[i] >= 'A' && searchName[i] <= 'Z')
                                 ? searchName[i] + 32 : searchName[i];
            lowerSearch[i] = '\0';

            if (strncmp(lowerClient, lowerSearch, 14) == 0)
            {
                printf("%-6u%-16s%-11s%10.2f\n",
                       client.acctNum, client.lastName,
                       client.firstName, client.balance);
                found++;
            }
        }
    }

    if (found == 0)
        printf("No account found with last name '%s'.\n", searchName);
    else
        printf("----------------------------------------------\n%d match(es) found.\n", found);
}

// ── 7. NEW: Deposit amount ─────────────────────────────────────────────────
void depositAmount(FILE *fPtr)
{
    unsigned int account;
    double amount;
    struct clientData client = {0, "", "", 0.0};

    printf("Enter account number to deposit into ( 1 - 100 ): ");
    scanf("%u", &account);

    if (account < 1 || account > MAX_ACCOUNTS)
    {
        printf("Invalid account number. Must be 1-100.\n");
        return;
    }

    fseek(fPtr, (account - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum == 0)
    {
        printf("Account #%u does not exist.\n", account);
        return;
    }

    printf("Current balance for %s %s: %.2f\n",
           client.firstName, client.lastName, client.balance);
    printf("Enter deposit amount: ");
    scanf("%lf", &amount);

    if (amount <= 0)
    {
        printf("Deposit amount must be positive.\n");
        return;
    }

    client.balance += amount;

    fseek(fPtr, (account - 1) * sizeof(struct clientData), SEEK_SET);
    fwrite(&client, sizeof(struct clientData), 1, fPtr);

    printf("Deposit successful. New balance for %s %s: %.2f\n",
           client.firstName, client.lastName, client.balance);

    char name[26];
    snprintf(name, sizeof(name), "%s %s", client.firstName, client.lastName);
    logTransaction("DEPOSIT", client.acctNum, name, amount, client.balance);
}

// ── 8. NEW: Withdraw amount ────────────────────────────────────────────────
void withdrawAmount(FILE *fPtr)
{
    unsigned int account;
    double amount;
    struct clientData client = {0, "", "", 0.0};

    printf("Enter account number to withdraw from ( 1 - 100 ): ");
    scanf("%u", &account);

    if (account < 1 || account > MAX_ACCOUNTS)
    {
        printf("Invalid account number. Must be 1-100.\n");
        return;
    }

    fseek(fPtr, (account - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum == 0)
    {
        printf("Account #%u does not exist.\n", account);
        return;
    }

    printf("Current balance for %s %s: %.2f\n",
           client.firstName, client.lastName, client.balance);
    printf("Enter withdrawal amount: ");
    scanf("%lf", &amount);

    if (amount <= 0)
    {
        printf("Withdrawal amount must be positive.\n");
        return;
    }

    if (amount > client.balance)
    {
        printf("Insufficient funds! Balance: %.2f, Requested: %.2f\n",
               client.balance, amount);
        return;
    }

    client.balance -= amount;

    fseek(fPtr, (account - 1) * sizeof(struct clientData), SEEK_SET);
    fwrite(&client, sizeof(struct clientData), 1, fPtr);

    printf("Withdrawal successful. New balance for %s %s: %.2f\n",
           client.firstName, client.lastName, client.balance);

    char name[26];
    snprintf(name, sizeof(name), "%s %s", client.firstName, client.lastName);
    logTransaction("WITHDRAW", client.acctNum, name, amount, client.balance);
}

// ── 9. NEW: View transaction history ──────────────────────────────────────
void viewTransactionHistory(void)
{
    FILE *logPtr;
    char line[256];
    int count = 0;

    if ((logPtr = fopen("transactions.txt", "r")) == NULL)
    {
        printf("No transaction history found (transactions.txt missing).\n");
        return;
    }

    printf("\n========== TRANSACTION HISTORY ==========\n");
    while (fgets(line, sizeof(line), logPtr) != NULL)
    {
        printf("%s", line);
        count++;
    }
    printf("=========================================\n");
    printf("Total log entries: %d\n", count);
    fclose(logPtr);
}

// ── Helper: Log a transaction to transactions.txt ─────────────────────────
void logTransaction(const char *type, unsigned int acctNum,
                    const char *name, double amount, double balance)
{
    FILE *logPtr;
    time_t now = time(NULL);
    char timeStr[32];
    struct tm *tmInfo = localtime(&now);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", tmInfo);

    if ((logPtr = fopen("transactions.txt", "a")) == NULL)
    {
        printf("Warning: Could not open transactions.txt for logging.\n");
        return;
    }

    fprintf(logPtr, "[%s] %-12s | Acct: %-3u | Name: %-25s | Amount: %10.2f | Balance: %10.2f\n",
            timeStr, type, acctNum, name, amount, balance);

    fclose(logPtr);
}

// ── Menu ───────────────────────────────────────────────────────────────────
unsigned int enterChoice(void)
{
    unsigned int menuChoice;

    printf("\n╔══════════════════════════════════════════╗\n");
    printf("║     BANK TRANSACTION SYSTEM - MENU      ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║  1  - Export accounts to accounts.txt   ║\n");
    printf("║  2  - Update an account (charge/pay)    ║\n");
    printf("║  3  - Add a new account                 ║\n");
    printf("║  4  - Delete an account                 ║\n");
    printf("║─────────── NEW FEATURES ─────────────── ║\n");
    printf("║  5  - List ALL accounts                 ║\n");
    printf("║  6  - Search account by last name       ║\n");
    printf("║  7  - Deposit amount                    ║\n");
    printf("║  8  - Withdraw amount                   ║\n");
    printf("║  9  - View transaction history          ║\n");
    printf("║─────────────────────────────────────────║\n");
    printf("║  11 - Exit program                      ║\n");
    printf("╚══════════════════════════════════════════╝\n");
    printf("? ");

    if (scanf("%u", &menuChoice) != 1)
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
        return 0;
    }

    return menuChoice;
}
