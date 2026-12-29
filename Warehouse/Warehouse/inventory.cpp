// inventory.cpp
#include "inventory.h"
#include "input.h"
#include "reports.h"
#include <iomanip>
#include <iostream>

// ---------- Search ----------

int search(const vector<Product>& list, int id, bool includeDeleted)
{
    int position = -1;
    for (int i = 0; i < (int)list.size() && position == -1; i++)
    {
        if (isValid(list[i]) && list[i].id == id && (list[i].active || includeDeleted))
        {
            position = i;
        }
    }
    return position;
}

// Finds the first match from "start", so calling it again gives the next match.
int search(const vector<Product>& list, const string& text, int start)
{
    string wanted = toLower(text);
    int position = -1;
    for (int i = start; i < (int)list.size() && position == -1; i++)
    {
        if (isValid(list[i]) && list[i].active)
        {
            bool inName = toLower(list[i].name).find(wanted) != string::npos;
            bool inCategory = toLower(list[i].category).find(wanted) != string::npos;
            if (inName || inCategory)
            {
                position = i;
            }
        }
    }
    return position;
}

// ---------- Sort ----------

// Returns true if a must be before b.
static bool comesBefore(const Product& a, const Product& b, SortField field)
{
    bool before = false;
    switch (field)
    {
    case SortField::CategoryThenPrice:
        if (toLower(a.category) == toLower(b.category))
        {
            before = a.price < b.price;
        }
        else
        {
            before = toLower(a.category) < toLower(b.category);
        }
        break;
    case SortField::Name:
        before = toLower(a.name) < toLower(b.name);
        break;
    case SortField::Id:
        before = a.id < b.id;
        break;
    case SortField::Price:
        before = a.price < b.price;
        break;
    case SortField::Quantity:
        before = a.getQuantity() < b.getQuantity();
        break;
    }
    return before;
}

// Selection sort: put the smallest of the remaining products in place i.
void sortProducts(vector<Product>& list, SortField field)
{
    int size = (int)list.size();
    for (int i = 0; i < size - 1; i++)
    {
        int smallest = i;
        for (int j = i + 1; j < size; j++)
        {
            if (comesBefore(list[j], list[smallest], field))
            {
                smallest = j;
            }
        }
        Product temp = list[i];
        list[i] = list[smallest];
        list[smallest] = temp;
    }
}

// ---------- Show ----------

vector<Product> activeProducts(const vector<Product>& all)
{
    vector<Product> result;
    for (int i = 0; i < (int)all.size(); i++)
    {
        if (isValid(all[i]) && all[i].active)
        {
            result.push_back(all[i]);
        }
    }
    return result;
}

vector<Product> lowProducts(const vector<Product>& all)
{
    vector<Product> active = activeProducts(all);
    vector<Product> result;
    for (int i = 0; i < (int)active.size(); i++)
    {
        if (active[i].isLow())
        {
            result.push_back(active[i]);
        }
    }
    return result;
}

void printProducts(const vector<Product>& list)
{
    if (list.size() == 0)
    {
        cout << "No products.\n";
        return;
    }

    cout << "\n" << left << setw(9) << "ID" << setw(NAME_SIZE) << "Name"
         << setw(CATEGORY_SIZE) << "Category" << right << setw(12) << "Price"
         << setw(10) << "Quantity" << setw(9) << "Minimum" << setw(12) << "Added" << "\n";
    for (int i = 0; i < (int)list.size(); i++)
    {
        cout << left << setw(9) << list[i].id << setw(NAME_SIZE) << list[i].name
             << setw(CATEGORY_SIZE) << list[i].category
             << right << fixed << setprecision(2) << setw(12) << list[i].price
             << setw(10) << list[i].getQuantity() << setw(9) << list[i].minQuantity
             << setw(12) << dateText(list[i].dateAdded) << "\n";
    }
}

void showLowStock(const RecordFile<Product>& productsFile)
{
    vector<Product> low = lowProducts(productsFile.readAll());
    if (low.size() == 0)
    {
        cout << "No low stock products.\n";
    }
    else
    {
        cout << "\n*** WARNING: " << low.size() << " product(s) with low stock ***";
        printProducts(low);
    }
}

// ---------- Add, edit, delete ----------

static double readPrice()
{
    return roundMoney(readDouble("Price: ", 0.01, MAX_PRICE));
}

static void addProduct(RecordFile<Product>& productsFile)
{
    vector<Product> list = productsFile.readAll();

    // The ID of a deleted product can not be used again, because old invoices use it.
    int id = readInt("Product ID: ", 1, 99999999);
    if (search(list, id, true) != -1)
    {
        cout << "This ID is already used.\n";
        return;
    }

    Product product;
    product.id = id;
    copyText(product.name, NAME_SIZE, readText("Name: ", NAME_SIZE));
    copyText(product.category, CATEGORY_SIZE, readText("Category: ", CATEGORY_SIZE));
    product.price = readPrice();
    product.setQuantity(readInt("Quantity: ", 0, MAX_QUANTITY));
    product.minQuantity = readInt("Low stock limit: ", 0, MAX_QUANTITY);
    product.dateAdded = today();

    if (productsFile.append(product))
    {
        cout << "Product added.\n";
    }
    else
    {
        cout << "Error: could not write the products file.\n";
    }
}

// Asks for an ID and returns the position of the product, or -1.
static int askForProduct(const vector<Product>& list)
{
    int position = search(list, readInt("Product ID: ", 1, 99999999));
    if (position == -1)
    {
        cout << "Product not found.\n";
    }
    return position;
}

static void editProduct(RecordFile<Product>& productsFile)
{
    vector<Product> list = productsFile.readAll();
    int position = askForProduct(list);
    if (position == -1)
    {
        return;
    }

    Product product = list[position];
    cout << "Editing: " << product.name << "\n"
         << "1. Name\n2. Category\n3. Price\n4. Quantity\n5. Low stock limit\n0. Cancel\n";
    int choice = readInt("Choice: ", 0, 5);
    switch (choice)
    {
    case 1:
        copyText(product.name, NAME_SIZE, readText("New name: ", NAME_SIZE));
        break;
    case 2:
        copyText(product.category, CATEGORY_SIZE, readText("New category: ", CATEGORY_SIZE));
        break;
    case 3:
        product.price = readPrice();
        break;
    case 4:
        product.setQuantity(readInt("New quantity: ", 0, MAX_QUANTITY));
        break;
    case 5:
        product.minQuantity = readInt("New low stock limit: ", 0, MAX_QUANTITY);
        break;
    }

    if (choice != 0)
    {
        // Only this record is written again, not the whole file.
        if (productsFile.writeAt(position, product))
        {
            cout << "Product updated.\n";
        }
        else
        {
            cout << "Error: could not write the products file.\n";
        }
    }
}

static void deleteProduct(RecordFile<Product>& productsFile)
{
    vector<Product> list = productsFile.readAll();
    int position = askForProduct(list);
    if (position == -1)
    {
        return;
    }

    Product product = list[position];
    if (readYesNo("Delete " + string(product.name) + "?"))
    {
        product.active = false;     // the record stays in its place
        if (productsFile.writeAt(position, product))
        {
            cout << "Product deleted.\n";
        }
        else
        {
            cout << "Error: could not write the products file.\n";
        }
    }
}

// ---------- Search and sort screens ----------

static void searchProducts(const RecordFile<Product>& productsFile)
{
    vector<Product> list = productsFile.readAll();
    vector<Product> active = activeProducts(list);
    vector<Product> found;

    cout << "Search by:\n1. ID\n2. Name or category\n3. Price range\n4. Quantity range\n";
    int choice = readInt("Choice: ", 1, 4);

    if (choice == 1)
    {
        int position = search(list, readInt("Product ID: ", 1, 99999999));
        if (position != -1)
        {
            found.push_back(list[position]);
        }
    }
    else if (choice == 2)
    {
        string text = readText("Text: ", NAME_SIZE);
        int position = search(list, text);
        while (position != -1)
        {
            found.push_back(list[position]);
            position = search(list, text, position + 1);
        }
    }
    else if (choice == 3)
    {
        double from = readDouble("From price: ", 0, MAX_PRICE);
        double to = readDouble("To price: ", from, MAX_PRICE);
        for (int i = 0; i < (int)active.size(); i++)
        {
            if (active[i].price >= from && active[i].price <= to)
            {
                found.push_back(active[i]);
            }
        }
    }
    else
    {
        int from = readInt("From quantity: ", 0, MAX_QUANTITY);
        int to = readInt("To quantity: ", from, MAX_QUANTITY);
        for (int i = 0; i < (int)active.size(); i++)
        {
            if (active[i].getQuantity() >= from && active[i].getQuantity() <= to)
            {
                found.push_back(active[i]);
            }
        }
    }
    printProducts(found);
}

// Sorts a copy in memory. The order of the records in the file does not change.
static void showSorted(const RecordFile<Product>& productsFile)
{
    vector<Product> list = activeProducts(productsFile.readAll());

    cout << "Sort by:\n1. Category then price\n2. Name\n3. ID\n4. Price\n5. Quantity\n";
    int choice = readInt("Choice: ", 1, 5);
    switch (choice)
    {
    case 1:
        sortProducts(list);         // the default argument
        break;
    case 2:
        sortProducts(list, SortField::Name);
        break;
    case 3:
        sortProducts(list, SortField::Id);
        break;
    case 4:
        sortProducts(list, SortField::Price);
        break;
    case 5:
        sortProducts(list, SortField::Quantity);
        break;
    }
    printProducts(list);
}

void inventoryMenu(RecordFile<Product>& productsFile, const RecordFile<Sale>& salesFile)
{
    showLowStock(productsFile);

    int choice = 0;
    do
    {
        cout << "\n--- Inventory ---\n"
             << "1. Show products (sorted)\n"
             << "2. Search\n"
             << "3. Add product\n"
             << "4. Edit product\n"
             << "5. Delete product\n"
             << "6. Low stock\n"
             << "7. Statistics\n"
             << "8. Export report.csv\n"
             << "0. Back\n";
        choice = readInt("Choice: ", 0, 8);
        switch (choice)
        {
        case 1:
            showSorted(productsFile);
            break;
        case 2:
            searchProducts(productsFile);
            break;
        case 3:
            addProduct(productsFile);
            break;
        case 4:
            editProduct(productsFile);
            break;
        case 5:
            deleteProduct(productsFile);
            break;
        case 6:
            showLowStock(productsFile);
            break;
        case 7:
            showStatistics(productsFile, salesFile);
            break;
        case 8:
            exportReport(productsFile, salesFile);
            break;
        }
    } while (choice != 0);
}
