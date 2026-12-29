// main.cpp : starts the program and shows the main menus.
#include <iostream>
#include <string>
#include "input.h"
#include "inventory.h"
#include "RecordFile.h"
#include "sales.h"
#include "types.h"
#include "users.h"
using namespace std;

void warnDamaged(const string& name, int damaged);
void userSession(RecordFile<Product>& productsFile, RecordFile<User>& usersFile,
                 RecordFile<Sale>& salesFile, RecordFile<JournalEntry>& journalFile,
                 const User& currentUser);

int main()
{
    RecordFile<Product> productsFile("products.dat");
    RecordFile<User> usersFile("users.dat");
    RecordFile<Sale> salesFile("sales.dat");
    RecordFile<JournalEntry> journalFile("journal.dat");

    cout << "=== Inventory and Sales System ===\n";
    warnDamaged("products.dat", productsFile.countDamaged());
    warnDamaged("users.dat", usersFile.countDamaged());
    warnDamaged("sales.dat", salesFile.countDamaged());
    recoverJournal(productsFile, salesFile, journalFile);

    if (!hasAdmin(usersFile) && !createFirstAdmin(usersFile))
    {
        return 1;
    }

    int choice = 0;
    do
    {
        cout << "\n1. Login\n0. Exit\n";
        choice = readInt("Choice: ", 0, 1);
        if (choice == 1)
        {
            User currentUser;
            if (login(usersFile, currentUser))
            {
                userSession(productsFile, usersFile, salesFile, journalFile, currentUser);
            }
        }
    } while (choice != 0);

    cout << "Goodbye.\n";
    return 0;
}

void warnDamaged(const string& name, int damaged)
{
    if (damaged > 0)
    {
        cout << "Warning: " << damaged << " damaged record(s) in " << name << " will be ignored.\n";
    }
}

void userSession(RecordFile<Product>& productsFile, RecordFile<User>& usersFile,
                 RecordFile<Sale>& salesFile, RecordFile<JournalEntry>& journalFile,
                 const User& currentUser)
{
    int choice = 0;
    do
    {
        cout << "\n=== " << currentUser.name << " (" << roleName(currentUser.role) << ") ===\n"
             << "1. Sell\n"
             << "2. Inventory\n"
             << "3. Users\n"
             << "0. Logout\n";
        choice = readInt("Choice: ", 0, 3);

        if (choice == 1)
        {
            sellMenu(productsFile, salesFile, journalFile, currentUser);
        }
        else if (choice != 0 && currentUser.role == Role::Seller)
        {
            cout << "Access denied: Sellers can only sell.\n";
        }
        else if (choice == 2)
        {
            // An unfinished sale must be completed first. If not, completing it later
            // would overwrite an edit on the same product.
            if (confirmPassword(currentUser) && recoverJournal(productsFile, salesFile, journalFile))
            {
                inventoryMenu(productsFile, salesFile);
            }
        }
        else if (choice == 3)
        {
            usersMenu(usersFile, currentUser);
        }
    } while (choice != 0);
}
