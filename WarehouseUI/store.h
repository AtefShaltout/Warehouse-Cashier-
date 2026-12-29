// store.h : all the logic of the program (products, sales, users, reports).
// There is no window code here. main.cpp calls these functions and shows the result.
#ifndef STORE_H
#define STORE_H

#include <string>
#include <vector>
#include "RecordFile.h"
#include "types.h"
using namespace std;

// What happened, and the message to show to the user.
struct Result
{
    bool ok = false;
    string message;
};

enum class SortField
{
    CategoryThenPrice,
    Name,
    Id,
    Price,
    Quantity
};

// Linear search (overloading): by ID, or by text in the name or the category.
// Both return the position, or -1 if nothing is found.
int search(const vector<Product>& list, int id, bool includeDeleted = false);
int search(const vector<Product>& list, const string& text, int start = 0);
void sortProducts(vector<Product>& list, SortField field = SortField::CategoryThenPrice);

double calcTotal(double unitPrice, int quantity, double discount = 0);
double netTotal(const Sale& sale);
double totalSales(const vector<Sale>& sales);
int bestSeller(const vector<Sale>& sales, int& unitsSold);

bool canManage(Role current, Role target);
string moneyText(double value);
string invoiceFileName(int invoiceNumber);

class Store
{
private:
    RecordFile<Product> productsFile;
    RecordFile<User> usersFile;
    RecordFile<Sale> salesFile;
    RecordFile<JournalEntry> journalFile;
    User currentUser;
    bool loggedIn;

    bool canUseInventory() const;
    bool applyEntry(JournalEntry entry);
    Result saveChanges(JournalEntry entry);
    Result checkProduct(const Product& product) const;

public:
    Store();

    // Start
    string startupWarnings();
    Result recoverJournal();
    bool hasAdmin() const;
    Result createFirstAdmin(const string& name, const string& password);

    // Users
    Result login(const string& name, const string& password);
    void logout();
    bool confirmPassword(const string& password) const;
    const User& user() const;
    vector<User> activeUsers() const;
    Result addUser(const string& name, const string& password, Role role);
    Result deleteUser(const string& name);

    // Products
    vector<Product> activeProducts() const;
    vector<Product> lowProducts() const;
    Result addProduct(Product product);
    Result updateProduct(const Product& changed);
    Result deleteProduct(int id);

    // Sales
    vector<Sale> validSales() const;
    Result sell(int productId, int quantity, double discount = 0);
    Result returnItems(int invoiceNumber, int quantity);
    Result exportReport() const;
};

#endif
