// store.h : all the logic of the program. There is no window code here.
#ifndef STORE_H
#define STORE_H

#include <string>
#include <vector>
#include "RecordFile.h"
#include "types.h"
using namespace std;

// Did it work, and the message to show to the user.
struct Result
{
    bool ok;
    string message;
};

enum class SortField { CategoryThenPrice, Name, Id, Price, Quantity };

// Linear search (overloading): by ID, or by text in the name or the category. -1 = not found.
int search(const vector<Product>& list, int id, bool includeDeleted = false);
int search(const vector<Product>& list, const string& text, int start = 0);
void sortProducts(vector<Product>& list, SortField field = SortField::CategoryThenPrice);

double calcTotal(double unitPrice, int quantity, double discount = 0);
double netTotal(const Sale& sale);
double totalSales(const vector<Sale>& sales);
string bestSeller(const vector<Sale>& sales);

void copyText(char destination[], int size, const string& source);
string toLower(string text);
string moneyText(double value);
string dateText(const Date& date);
string roleName(Role role);
string invoiceFileName(int invoiceNumber);

class Store
{
private:
    RecordFile<Product> productsFile;
    RecordFile<User> usersFile;
    RecordFile<Sale> salesFile;
    RecordFile<JournalEntry> journalFile;

    bool applyEntry(JournalEntry entry);
    Result saveChanges(JournalEntry entry);
    Result recoverJournal();
    Result saveProduct(int position, const Product& product);

public:
    User user;                  // the user who is logged in
    bool loggedIn = false;

    Store();
    string startupWarnings();

    bool hasAdmin() const;
    bool canManage(Role target) const;
    Result login(const string& name, const string& password);
    Result addUser(const string& name, const string& password, Role role);
    Result deleteUser(const string& name);
    vector<User> activeUsers() const;

    vector<Product> activeProducts() const;
    vector<Product> lowProducts() const;
    Result addProduct(Product product);
    Result updateProduct(Product product);
    Result deleteProduct(int id);

    vector<Sale> validSales() const;
    Result sell(int productId, int quantity, double discount = 0);
    Result returnItems(int invoiceNumber, int quantity);
    Result exportReport() const;
};

#endif
