// types.cpp
#define _CRT_SECURE_NO_WARNINGS     // lets Visual Studio accept localtime
#include "types.h"
#include <cctype>
#include <cmath>
#include <ctime>

// ---------- Product ----------

int Product::getQuantity() const
{
    return quantity;
}

bool Product::setQuantity(int newQuantity)
{
    if (newQuantity < 0)
    {
        return false;
    }
    quantity = newQuantity;
    return true;
}

// Refuses to sell more than what we have.
bool Product::sell(int amount)
{
    if (amount <= 0 || amount > quantity)
    {
        return false;
    }
    quantity = quantity - amount;
    return true;
}

bool Product::addStock(int amount)
{
    if (amount <= 0)
    {
        return false;
    }
    quantity = quantity + amount;
    return true;
}

bool Product::isLow() const
{
    return quantity <= minQuantity;
}

// ---------- Helpers ----------

// Copies a string into a fixed char array and always ends it with '\0'.
void copyText(char destination[], int size, const string& source)
{
    int i = 0;
    while (i < size - 1 && i < (int)source.length())
    {
        destination[i] = source[i];
        i++;
    }
    destination[i] = '\0';
}

string toLower(string text)
{
    for (int i = 0; i < (int)text.length(); i++)
    {
        text[i] = (char)tolower((unsigned char)text[i]);
    }
    return text;
}

string roleName(Role role)
{
    string name = "Seller";
    if (role == Role::Admin)
    {
        name = "Admin";
    }
    else if (role == Role::Manager)
    {
        name = "Manager";
    }
    return name;
}

string dateText(const Date& date)
{
    return to_string(date.day) + "/" + to_string(date.month) + "/" + to_string(date.year);
}

Date today()
{
    time_t now = time(0);
    tm* parts = localtime(&now);

    Date date;
    date.day = parts->tm_mday;
    date.month = parts->tm_mon + 1;         // tm_mon starts from 0
    date.year = parts->tm_year + 1900;      // tm_year counts from 1900
    return date;
}

// Rounds to 2 decimal places.
double roundMoney(double value)
{
    return floor(value * 100.0 + 0.5) / 100.0;
}

// ---------- Checks on records from the files ----------

// The text must not be empty, and must have '\0' inside the array.
static bool isTextValid(const char text[], int size)
{
    bool foundEnd = false;
    for (int i = 0; i < size && !foundEnd; i++)
    {
        if (text[i] == '\0')
        {
            foundEnd = true;
        }
    }
    return foundEnd && text[0] != '\0';
}

static bool isDateValid(const Date& date)
{
    return date.day >= 1 && date.day <= 31
        && date.month >= 1 && date.month <= 12
        && date.year >= 1900;
}

bool isValid(const Product& product)
{
    return product.id > 0
        && isTextValid(product.name, NAME_SIZE)
        && isTextValid(product.category, CATEGORY_SIZE)
        && product.price > 0 && product.price <= MAX_PRICE
        && product.getQuantity() >= 0
        && product.minQuantity >= 0
        && isDateValid(product.dateAdded);
}

bool isValid(const User& user)
{
    int role = (int)user.role;
    return isTextValid(user.name, NAME_SIZE)
        && isTextValid(user.password, PASSWORD_SIZE)
        && role >= 0 && role <= 2;
}

bool isValid(const Sale& sale)
{
    return sale.invoiceNumber >= FIRST_INVOICE
        && sale.productId > 0
        && isTextValid(sale.productName, NAME_SIZE)
        && isTextValid(sale.seller, NAME_SIZE)
        && sale.unitPrice > 0 && sale.unitPrice <= MAX_PRICE
        && sale.quantity > 0
        && sale.discount >= 0 && sale.discount <= MAX_DISCOUNT
        && sale.total >= 0
        && sale.returnedQuantity >= 0 && sale.returnedQuantity <= sale.quantity
        && isDateValid(sale.date);
}

bool isValid(const JournalEntry& entry)
{
    return entry.productPosition >= 0
        && entry.salePosition >= 0
        && isValid(entry.product)
        && isValid(entry.sale)
        && entry.product.id == entry.sale.productId
        && entry.sale.invoiceNumber == FIRST_INVOICE + entry.salePosition;
}
