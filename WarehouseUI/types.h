// types.h : the records that we save in the files, and small helper functions.
#ifndef TYPES_H
#define TYPES_H

#include <string>
using namespace std;

const int NAME_SIZE = 30;           // 29 letters + '\0'
const int CATEGORY_SIZE = 20;
const int PASSWORD_SIZE = 20;

const int MAX_QUANTITY = 1000000;
const double MAX_PRICE = 1000000;
const double MAX_DISCOUNT = 20;     // percent
const int FIRST_INVOICE = 1001;

enum class Role
{
    Admin,
    Manager,
    Seller
};

struct Date
{
    int day = 0;
    int month = 0;
    int year = 0;
};

struct User
{
    char name[NAME_SIZE] = "";
    char password[PASSWORD_SIZE] = "";
    Role role = Role::Seller;
    bool active = true;             // false means deleted
};

struct Sale
{
    int invoiceNumber = 0;
    int productId = 0;
    char productName[NAME_SIZE] = "";
    double unitPrice = 0;           // the price at the time of the sale
    int quantity = 0;
    double discount = 0;            // percent
    double total = 0;               // after the discount
    int returnedQuantity = 0;
    char seller[NAME_SIZE] = "";
    Date date;                      // nested struct
};

// quantity is private, so it can only change through functions that check first.
class Product
{
private:
    int quantity = 0;

public:
    int id = 0;
    char name[NAME_SIZE] = "";
    char category[CATEGORY_SIZE] = "";
    double price = 0;
    int minQuantity = 0;            // low stock limit
    bool active = true;             // false means deleted
    Date dateAdded;                 // nested struct

    int getQuantity() const;
    bool setQuantity(int newQuantity);
    bool sell(int amount);
    bool addStock(int amount);
    bool isLow() const;
};

// Empty   = no unfinished operation.
// Pending = an operation started and must be completed.
enum class JournalState
{
    Empty,
    Pending
};

// The final values of one sale or return, and the places to write them.
struct JournalEntry
{
    JournalState state = JournalState::Empty;
    int productPosition = 0;
    Product product;                // the product after the change
    int salePosition = 0;
    Sale sale;                      // the sale after the change
};

// Helpers
void copyText(char destination[], int size, const string& source);
string toLower(string text);
string roleName(Role role);
string dateText(const Date& date);
Date today();
double roundMoney(double value);

// Checks on a record that was read from a file (overloading)
bool isValid(const Product& product);
bool isValid(const User& user);
bool isValid(const Sale& sale);
bool isValid(const JournalEntry& entry);

#endif
