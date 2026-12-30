// main.cpp : the menus. The logic is in store.cpp.
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "store.h"

Store store;

// ---------- Input ----------

// Removes the spaces from both ends.
string trim(const string& text)
{
    int first = 0;
    int last = (int)text.length() - 1;
    while (first <= last && (text[first] == ' ' || text[first] == '\t'))
        first++;
    while (last >= first && (text[last] == ' ' || text[last] == '\t'))
        last--;
    return text.substr(first, last - first + 1);
}

// Reads one line that is not empty.
string readText(const string& prompt, int size = 100)
{
    string text;
    while (text == "" || (int)text.length() > size - 1)
    {
        cout << prompt;
        if (!getline(cin, text))
            exit(0);                // the input was closed, no more input can come
        text = trim(text);
        if (text == "" || (int)text.length() > size - 1)
            cout << "Please enter 1 to " << size - 1 << " letters.\n";
    }
    return text;
}

// Works with int and double. Refuses "abc", "5abc" and numbers outside the range.
template <class T>
T readNumber(const string& prompt, T minValue, T maxValue)
{
    T value = 0;
    bool done = false;
    while (!done)
    {
        cout << prompt;
        cin >> value;
        if (cin.eof() && cin.fail())
            exit(0);                    // the input was closed
        if (cin.fail())                 // letters, not a number
        {
            cin.clear();
            cin.ignore(1000, '\n');
        }
        else
        {
            string rest;
            getline(cin, rest);         // "5abc" leaves "abc" here
            done = trim(rest) == "" && value >= minValue && value <= maxValue;
        }
        if (!done)
            cout << "Please enter a number from " << minValue << " to " << maxValue << ".\n";
    }
    return value;
}

bool readYesNo(const string& prompt)
{
    string answer = toLower(readText(prompt + " (y/n): "));
    while (answer != "y" && answer != "n")
        answer = toLower(readText("Please enter y or n: "));
    return answer == "y";
}

int readId() { return readNumber("Product ID: ", 1, 99999999); }

// ---------- Sell ----------

void printProducts(const vector<Product>& list)
{
    cout << "\n" << left << setw(9) << "ID" << setw(NAME_SIZE) << "Name" << setw(CATEGORY_SIZE) << "Category"
         << right << setw(12) << "Price" << setw(10) << "Quantity" << setw(9) << "Minimum" << setw(12) << "Added" << "\n";
    for (const Product& p : list)
        cout << left << setw(9) << p.id << setw(NAME_SIZE) << p.name << setw(CATEGORY_SIZE) << p.category
             << right << setw(12) << p.price << setw(10) << p.getQuantity() << setw(9) << p.minQuantity
             << setw(12) << dateText(p.dateAdded) << "\n";
    cout << list.size() << " product(s).\n";
}

void sellProduct()
{
    vector<Product> list = store.activeProducts();
    int position = search(list, readId());
    if (position == -1)
    {
        cout << "Product not found.\n";
        return;
    }
    const Product& p = list[position];
    cout << p.name << " | price " << p.price << " | available " << p.getQuantity() << "\n";

    int quantity = readNumber("Quantity to sell: ", 1, MAX_QUANTITY);
    double discount = 0;
    if (quantity <= p.getQuantity())        // if not, store.sell refuses the sale
    {
        discount = readNumber("Discount % (0 for none): ", 0.0, MAX_DISCOUNT);
        cout << "Total: " << calcTotal(p.price, quantity, discount) << "\n";
        if (!readYesNo("Confirm the sale?"))
            return;
    }
    cout << store.sell(p.id, quantity, discount).message << "\n";
}

void returnProduct()
{
    int invoice = readNumber("Invoice number: ", 1, 99999999);
    int quantity = readNumber("Quantity to return: ", 1, MAX_QUANTITY);
    cout << store.returnItems(invoice, quantity).message << "\n";
}

void sellMenu()
{
    int choice = -1;
    while (choice != 0)
    {
        cout << "\n--- Sell ---\n1. New sale\n2. Return\n3. Show products\n0. Back\n";
        choice = readNumber("Choice: ", 0, 3);
        if (choice == 1)
            sellProduct();
        else if (choice == 2)
            returnProduct();
        else if (choice == 3)
        {
            vector<Product> list = store.activeProducts();
            sortProducts(list);             // the default argument
            printProducts(list);
        }
    }
}

// ---------- Inventory ----------

void showLowStock()
{
    vector<Product> low = store.lowProducts();
    if (low.size() == 0)
        cout << "No low stock products.\n";
    else
    {
        cout << "\n*** WARNING: low stock ***";
        printProducts(low);
    }
}

void showSorted()
{
    vector<Product> list = store.activeProducts();
    cout << "Sort by:\n1. Category then price\n2. Name\n3. ID\n4. Price\n5. Quantity\n";
    SortField fields[] = { SortField::CategoryThenPrice, SortField::Name, SortField::Id, SortField::Price, SortField::Quantity };
    sortProducts(list, fields[readNumber("Choice: ", 1, 5) - 1]);
    printProducts(list);
}

void searchProducts()
{
    vector<Product> list = store.activeProducts(), found;
    cout << "Search by:\n1. ID\n2. Name or category\n3. Price range\n4. Quantity range\n";
    int choice = readNumber("Choice: ", 1, 4);
    if (choice == 1)
    {
        int position = search(list, readId());
        if (position != -1)
            found.push_back(list[position]);
    }
    else if (choice == 2)
    {
        string text = readText("Text: ");
        for (int i = search(list, text); i != -1; i = search(list, text, i + 1))
            found.push_back(list[i]);
    }
    else
    {
        double from = readNumber("From: ", 0.0, MAX_PRICE);
        double to = readNumber("To: ", from, MAX_PRICE);
        for (const Product& p : list)
        {
            double value = p.price;
            if (choice == 4)
                value = p.getQuantity();
            if (value >= from && value <= to)
                found.push_back(p);
        }
    }
    printProducts(found);
}

// Asks for one field of the product and changes it.
void readField(Product& p, int field)
{
    if (field == 1)
        copyText(p.name, NAME_SIZE, readText("Name: ", NAME_SIZE));
    else if (field == 2)
        copyText(p.category, CATEGORY_SIZE, readText("Category: ", CATEGORY_SIZE));
    else if (field == 3)
        p.price = readNumber("Price: ", 0.01, MAX_PRICE);
    else if (field == 4)
        p.setQuantity(readNumber("Quantity: ", 0, MAX_QUANTITY));
    else if (field == 5)
        p.minQuantity = readNumber("Low stock limit: ", 0, MAX_QUANTITY);
}

void addProduct()
{
    Product p;
    p.id = readId();
    for (int field = 1; field <= 5; field++)
        readField(p, field);
    cout << store.addProduct(p).message << "\n";
}

// Edits or deletes one product.
void changeProduct(bool isDelete)
{
    vector<Product> list = store.activeProducts();
    int position = search(list, readId());
    if (position == -1)
        cout << "Product not found.\n";
    else if (isDelete)
    {
        if (readYesNo("Delete " + string(list[position].name) + "?"))
            cout << store.deleteProduct(list[position].id).message << "\n";
    }
    else
    {
        cout << list[position].name << ":\n1. Name\n2. Category\n3. Price\n4. Quantity\n5. Low stock limit\n0. Cancel\n";
        int field = readNumber("Choice: ", 0, 5);
        readField(list[position], field);
        if (field != 0)
            cout << store.updateProduct(list[position]).message << "\n";
    }
}

void showStatistics()
{
    vector<Sale> sales = store.validSales();
    cout << "\nTotal sales after returns: " << totalSales(sales) << "\n"
         << "Best-selling product: " << bestSeller(sales) << "\n";
    showLowStock();
}

void inventoryMenu()
{
    showLowStock();
    int choice = -1;
    while (choice != 0)
    {
        cout << "\n--- Inventory ---\n1. Show products (sorted)\n2. Search\n3. Add product\n4. Edit product\n"
             << "5. Delete product\n6. Low stock\n7. Statistics\n8. Export report.csv\n0. Back\n";
        choice = readNumber("Choice: ", 0, 8);
        switch (choice)
        {
        case 1: showSorted();         break;
        case 2: searchProducts();     break;
        case 3: addProduct();         break;
        case 4: changeProduct(false); break;
        case 5: changeProduct(true);  break;
        case 6: showLowStock();       break;
        case 7: showStatistics();     break;
        case 8: cout << store.exportReport().message << "\n"; break;
        }
    }
}

// ---------- Users ----------

void addUser(Role role)
{
    string name = readText("User name: ", NAME_SIZE);
    string password = readText("Password: ", PASSWORD_SIZE);
    cout << store.addUser(name, password, role).message << "\n";
}

void usersMenu()
{
    int choice = -1;
    while (choice != 0)
    {
        cout << "\n--- Users ---\n1. Show users\n2. Add user\n3. Delete user\n0. Back\n";
        choice = readNumber("Choice: ", 0, 3);
        if (choice == 1)
        {
            for (const User& u : store.activeUsers())
                cout << left << setw(NAME_SIZE) << u.name << roleName(u.role) << "\n";
        }
        else if (choice == 2)
        {
            Role role = Role::Seller;
            if (store.canManage(Role::Manager) && readNumber("Role (1 = Manager, 2 = Seller): ", 1, 2) == 1)
                role = Role::Manager;
            addUser(role);
        }
        else if (choice == 3)
        {
            string name = readText("Name of the user to delete: ");
            if (readYesNo("Delete " + name + "?"))
                cout << store.deleteUser(name).message << "\n";
        }
    }
}

// ---------- Start ----------

// The inventory needs the password of the same account again.
bool confirmPassword(int attempts = 3)
{
    bool correct = false;
    while (attempts > 0 && !correct)
    {
        correct = readText("Enter your password again: ") == store.user.password;
        attempts--;
        if (!correct)
            cout << "Wrong password. Attempts left: " << attempts << "\n";
    }
    return correct;
}

void userSession()
{
    int choice = -1;
    while (choice != 0)
    {
        cout << "\n=== " << store.user.name << " (" << roleName(store.user.role) << ") ===\n"
             << "1. Sell\n2. Inventory\n3. Users\n0. Logout\n";
        choice = readNumber("Choice: ", 0, 3);
        if (choice == 1)
            sellMenu();
        else if (choice != 0 && store.user.role == Role::Seller)
            cout << "Access denied: Sellers can only sell.\n";
        else if (choice == 2 && confirmPassword())
            inventoryMenu();
        else if (choice == 3)
            usersMenu();
    }
    store.loggedIn = false;
}

int main()
{
    cout << fixed << setprecision(2) << "=== Inventory and Sales System ===\n" << store.startupWarnings() << "\n";
    while (!store.hasAdmin())
    {
        cout << "There is no Admin yet. Create the Admin account.\n";
        addUser(Role::Admin);
    }

    int choice = -1;
    while (choice != 0)
    {
        cout << "\n1. Login\n0. Exit\n";
        choice = readNumber("Choice: ", 0, 1);
        if (choice == 1)
        {
            string name = readText("User name: ");
            Result result = store.login(name, readText("Password: "));
            cout << result.message << "\n";
            if (result.ok)
                userSession();
        }
    }
    return 0;
}
