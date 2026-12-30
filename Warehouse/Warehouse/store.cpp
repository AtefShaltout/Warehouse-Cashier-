// store.cpp
#define _CRT_SECURE_NO_WARNINGS     // lets Visual Studio accept localtime
#include "store.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iomanip>

// For the demo only: true stops the program in the middle of a sale or a return.
// Open the program again and it completes the operation from the journal.
const bool CRASH_TEST = false;

const string WRITE_ERROR = "A file could not be written. Nothing was saved.";
const string NOT_ALLOWED = "You are not allowed to do this.";

// ---------- Small helpers ----------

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
    for (char& letter : text)
        if (letter >= 'A' && letter <= 'Z')
            letter = letter - 'A' + 'a';
    return text;
}

double roundMoney(double value)
{
    return floor(value * 100.0 + 0.5) / 100.0;
}

// to_string gives 6 digits after the point ("14.400000"), and we keep 2.
string moneyText(double value)
{
    string text = to_string(roundMoney(value));
    return text.substr(0, text.find(".") + 3);
}

string dateText(const Date& date)
{
    return to_string(date.day) + "/" + to_string(date.month) + "/" + to_string(date.year);
}

string roleName(Role role)
{
    const string names[] = { "Admin", "Manager", "Seller" };
    return names[(int)role];
}

string invoiceFileName(int invoiceNumber)
{
    return "invoice_" + to_string(invoiceNumber) + ".txt";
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

Result makeResult(bool ok, const string& message)
{
    Result result;
    result.ok = ok;
    result.message = message;
    return result;
}

// ---------- Checks on records from the files ----------

// The text must not be empty, and must have '\0' inside the array.
bool isTextValid(const char text[], int size)
{
    bool hasEnd = false;
    for (int i = 0; i < size; i++)
        if (text[i] == '\0')
            hasEnd = true;
    return hasEnd && text[0] != '\0';
}

bool isValid(const Product& p)
{
    return p.id > 0 && isTextValid(p.name, NAME_SIZE) && isTextValid(p.category, CATEGORY_SIZE)
        && p.price > 0 && p.price <= MAX_PRICE && p.getQuantity() >= 0 && p.minQuantity >= 0;
}

bool isValid(const User& u)
{
    return isTextValid(u.name, NAME_SIZE) && isTextValid(u.password, PASSWORD_SIZE)
        && (int)u.role >= 0 && (int)u.role <= 2;
}

bool isValid(const Sale& s)
{
    return s.invoiceNumber >= FIRST_INVOICE && s.productId > 0 && s.quantity > 0
        && isTextValid(s.productName, NAME_SIZE) && isTextValid(s.seller, NAME_SIZE)
        && s.unitPrice > 0 && s.unitPrice <= MAX_PRICE && s.total >= 0
        && s.discount >= 0 && s.discount <= MAX_DISCOUNT
        && s.returnedQuantity >= 0 && s.returnedQuantity <= s.quantity;
}

bool isValid(const JournalEntry& e)
{
    return e.productPosition >= 0 && e.salePosition >= 0 && isValid(e.product) && isValid(e.sale)
        && e.product.id == e.sale.productId && e.sale.invoiceNumber == FIRST_INVOICE + e.salePosition;
}

// ---------- Search and sort ----------

int search(const vector<Product>& list, int id, bool includeDeleted)
{
    for (int i = 0; i < (int)list.size(); i++)
        if (isValid(list[i]) && list[i].id == id && (list[i].active || includeDeleted))
            return i;
    return -1;
}

// Finds the first match from "start", so calling it again gives the next match.
int search(const vector<Product>& list, const string& text, int start)
{
    string wanted = toLower(text);
    for (int i = start; i < (int)list.size(); i++)
        if (isValid(list[i]) && list[i].active
            && (toLower(list[i].name).find(wanted) != string::npos
                || toLower(list[i].category).find(wanted) != string::npos))
            return i;
    return -1;
}

// Returns true if a must be before b.
bool comesBefore(const Product& a, const Product& b, SortField field)
{
    switch (field)
    {
    case SortField::Name:     return toLower(a.name) < toLower(b.name);
    case SortField::Id:       return a.id < b.id;
    case SortField::Price:    return a.price < b.price;
    case SortField::Quantity: return a.getQuantity() < b.getQuantity();
    default:
        if (toLower(a.category) == toLower(b.category))
            return a.price < b.price;
        return toLower(a.category) < toLower(b.category);
    }
}

// Selection sort: put the smallest of the remaining products in place i.
void sortProducts(vector<Product>& list, SortField field)
{
    for (int i = 0; i < (int)list.size() - 1; i++)
    {
        int smallest = i;
        for (int j = i + 1; j < (int)list.size(); j++)
            if (comesBefore(list[j], list[smallest], field))
                smallest = j;
        Product temp = list[i];
        list[i] = list[smallest];
        list[smallest] = temp;
    }
}

// ---------- Totals ----------

// discount is a percent. Without it, the result is the full price.
double calcTotal(double unitPrice, int quantity, double discount)
{
    return roundMoney(unitPrice * quantity * (100 - discount) / 100);
}

// The total of the items that were not returned.
double netTotal(const Sale& sale)
{
    return calcTotal(sale.unitPrice, sale.quantity - sale.returnedQuantity, sale.discount);
}

double totalSales(const vector<Sale>& sales)
{
    double sum = 0;
    for (const Sale& sale : sales)
        sum += netTotal(sale);
    return sum;
}

// For each sale, counts all the units of its product, and keeps the biggest.
string bestSeller(const vector<Sale>& sales)
{
    string best = "None yet";
    int most = 0;
    for (const Sale& sale : sales)
    {
        int units = 0;
        for (const Sale& other : sales)
            if (other.productId == sale.productId)
                units += other.quantity - other.returnedQuantity;
        if (units > most)
        {
            most = units;
            best = string(sale.productName) + " (" + to_string(units) + ")";
        }
    }
    return best;
}

// ---------- Start ----------

Store::Store()
    : productsFile("products.dat"), usersFile("users.dat"), salesFile("sales.dat"), journalFile("journal.dat")
{
}

template <class T>
int countDamaged(const RecordFile<T>& file)
{
    int damaged = 0;
    for (const T& record : file.readAll())
        if (!isValid(record))
            damaged++;
    return damaged;
}

string Store::startupWarnings()
{
    int damaged = countDamaged(productsFile) + countDamaged(usersFile) + countDamaged(salesFile);
    string text;
    if (damaged > 0)
        text = to_string(damaged) + " damaged record(s) in the files will be ignored. ";
    return text + recoverJournal().message;
}

// ---------- Users ----------

int findUser(const vector<User>& list, const string& name)
{
    for (int i = 0; i < (int)list.size(); i++)
        if (isValid(list[i]) && list[i].active && list[i].name == name)
            return i;
    return -1;
}

vector<User> Store::activeUsers() const
{
    vector<User> result;
    for (const User& u : usersFile.readAll())
        if (isValid(u) && u.active)
            result.push_back(u);
    return result;
}

bool Store::hasAdmin() const
{
    for (const User& u : activeUsers())
        if (u.role == Role::Admin)
            return true;
    return false;
}

// Admin manages Managers and Sellers. Manager manages Sellers only.
// Nobody manages an Admin, except creating the first one.
bool Store::canManage(Role target) const
{
    if (target == Role::Admin)
        return !hasAdmin();
    return loggedIn && (user.role == Role::Admin || (user.role == Role::Manager && target == Role::Seller));
}

Result Store::login(const string& name, const string& password)
{
    vector<User> list = usersFile.readAll();
    int position = findUser(list, name);
    if (position == -1 || list[position].password != password)
        return makeResult(false, "Wrong user name or password.");
    user = list[position];
    loggedIn = true;
    return makeResult(true, "Welcome, " + name + ".");
}

Result Store::addUser(const string& name, const string& password, Role role)
{
    if (!canManage(role))
        return makeResult(false, NOT_ALLOWED);
    if (name == "" || (int)name.length() > NAME_SIZE - 1)
        return makeResult(false, "The user name must have 1 to " + to_string(NAME_SIZE - 1) + " letters.");
    if (password == "" || (int)password.length() > PASSWORD_SIZE - 1)
        return makeResult(false, "The password must have 1 to " + to_string(PASSWORD_SIZE - 1) + " letters.");
    if (findUser(usersFile.readAll(), name) != -1)
        return makeResult(false, "This user name is already used.");

    User added;
    copyText(added.name, NAME_SIZE, name);
    copyText(added.password, PASSWORD_SIZE, password);
    added.role = role;
    if (!usersFile.append(added))
        return makeResult(false, WRITE_ERROR);
    return makeResult(true, roleName(role) + " " + name + " was added.");
}

Result Store::deleteUser(const string& name)
{
    vector<User> list = usersFile.readAll();
    int position = findUser(list, name);
    if (position == -1)
        return makeResult(false, "User not found.");
    if (list[position].role == Role::Admin || !canManage(list[position].role))
        return makeResult(false, NOT_ALLOWED);
    list[position].active = false;          // the record stays in its place
    if (!usersFile.writeAt(position, list[position]))
        return makeResult(false, WRITE_ERROR);
    return makeResult(true, name + " was deleted.");
}

// ---------- Products ----------

vector<Product> Store::activeProducts() const
{
    vector<Product> result;
    for (const Product& p : productsFile.readAll())
        if (isValid(p) && p.active)
            result.push_back(p);
    return result;
}

vector<Product> Store::lowProducts() const
{
    vector<Product> result;
    for (const Product& p : activeProducts())
        if (p.isLow())
            result.push_back(p);
    return result;
}

// Checks one product and writes its record only, not the whole file.
Result Store::saveProduct(int position, const Product& product)
{
    if (!loggedIn || user.role == Role::Seller)
        return makeResult(false, NOT_ALLOWED);
    if (!isValid(product) || product.getQuantity() > MAX_QUANTITY || product.minQuantity > MAX_QUANTITY)
        return makeResult(false, "The price must be from 0.01 to 1000000, and quantities from 0 to 1000000.");

    // An unfinished sale must be completed first. If not, completing it later would overwrite this edit.
    Result recovered = recoverJournal();
    if (!recovered.ok)
        return recovered;
    if (!productsFile.writeAt(position, product))
        return makeResult(false, WRITE_ERROR);
    return makeResult(true, string(product.name) + " was saved.");
}

Result Store::addProduct(Product product)
{
    // The ID of a deleted product can not be used again, because old invoices use it.
    if (search(productsFile.readAll(), product.id, true) != -1)
        return makeResult(false, "This product ID is already used.");
    product.price = roundMoney(product.price);
    product.dateAdded = today();
    return saveProduct(productsFile.count(), product);
}

Result Store::updateProduct(Product product)
{
    vector<Product> list = productsFile.readAll();
    int position = search(list, product.id);
    if (position == -1)
        return makeResult(false, "Product not found.");
    product.price = roundMoney(product.price);
    product.dateAdded = list[position].dateAdded;
    return saveProduct(position, product);
}

Result Store::deleteProduct(int id)
{
    vector<Product> list = productsFile.readAll();
    int position = search(list, id);
    if (position == -1)
        return makeResult(false, "Product not found.");
    list[position].active = false;          // the record stays in its place
    Result result = saveProduct(position, list[position]);
    if (result.ok)
        result.message = string(list[position].name) + " was deleted.";
    return result;
}

// ---------- Journal: protects a sale if the program stops in the middle ----------

bool writeInvoice(const Sale& sale)
{
    ofstream out(invoiceFileName(sale.invoiceNumber));
    out << fixed << setprecision(2)
        << "INVOICE " << sale.invoiceNumber << "\n"
        << "Date:       " << dateText(sale.date) << "\n"
        << "Seller:     " << sale.seller << "\n"
        << "Product:    " << sale.productName << " (ID " << sale.productId << ")\n"
        << "Unit price: " << sale.unitPrice << "\n"
        << "Quantity:   " << sale.quantity << "\n"
        << "Subtotal:   " << calcTotal(sale.unitPrice, sale.quantity) << "\n"
        << "Discount:   " << sale.discount << "%\n"
        << "TOTAL:      " << sale.total << "\n";
    if (sale.returnedQuantity > 0)
        out << "Returned:   " << sale.returnedQuantity << "\n"
            << "NET TOTAL:  " << netTotal(sale) << "\n";
    out.close();
    return out.good();
}

// Writes final values in known places, so doing it twice gives the same result as once.
bool Store::applyEntry(JournalEntry entry)
{
    if (!productsFile.writeAt(entry.productPosition, entry.product)
        || !salesFile.writeAt(entry.salePosition, entry.sale)
        || !writeInvoice(entry.sale))
        return false;
    entry.state = JournalState::Empty;
    return journalFile.writeAt(0, entry);
}

// The only place that saves a sale or a return. It writes in the journal first,
// and after Pending is written, the operation must be completed.
Result Store::saveChanges(JournalEntry entry)
{
    entry.state = JournalState::Empty;
    bool ready = journalFile.writeAt(0, entry);
    entry.state = JournalState::Pending;
    if (!ready || !journalFile.writeAt(0, entry))
        return makeResult(false, WRITE_ERROR);
    if (CRASH_TEST)
    {
        productsFile.writeAt(entry.productPosition, entry.product);     // the stock changes
        exit(1);                                                        // and the sale is not saved
    }
    if (!applyEntry(entry))
        return makeResult(false, "A file could not be written. The operation will be completed later. Do not enter it again.");
    return makeResult(true, "");
}

// Completes an operation that stopped in the middle. Fails only if it still can not be completed.
Result Store::recoverJournal()
{
    JournalEntry entry;
    if (!journalFile.readAt(0, entry) || entry.state != JournalState::Pending)
        return makeResult(true, "");         // nothing is unfinished
    if (!isValid(entry) || entry.productPosition >= productsFile.count() || entry.salePosition > salesFile.count())
    {
        JournalEntry empty;
        return makeResult(journalFile.writeAt(0, empty), "journal.dat was damaged and was ignored.");
    }

    string invoice = "Invoice " + to_string(entry.sale.invoiceNumber);
    if (!applyEntry(entry))
        return makeResult(false, invoice + " is not complete, because a file can not be written. Try again later.");
    return makeResult(true, "Recovered: " + invoice + " was completed.");
}

// ---------- Sales ----------

vector<Sale> Store::validSales() const
{
    vector<Sale> result;
    for (const Sale& s : salesFile.readAll())
        if (isValid(s))
            result.push_back(s);
    return result;
}

Result Store::sell(int productId, int quantity, double discount)
{
    if (!loggedIn)
        return makeResult(false, NOT_ALLOWED);
    Result recovered = recoverJournal();
    if (!recovered.ok)
        return recovered;

    vector<Product> list = productsFile.readAll();
    JournalEntry entry;
    entry.productPosition = search(list, productId);
    if (entry.productPosition == -1)
        return makeResult(false, "Product not found.");
    if (!(discount >= 0 && discount <= MAX_DISCOUNT))
        return makeResult(false, "The discount must be from 0 to 20%.");

    entry.product = list[entry.productPosition];        // a copy, nothing is saved yet
    if (!entry.product.sell(quantity))
        return makeResult(false, "Sale refused: the quantity must be 1 or more, and only " + to_string(entry.product.getQuantity()) + " available.");

    entry.salePosition = salesFile.count();
    Sale& sale = entry.sale;
    sale.invoiceNumber = FIRST_INVOICE + entry.salePosition;
    sale.productId = productId;
    copyText(sale.productName, NAME_SIZE, entry.product.name);
    sale.unitPrice = entry.product.price;
    sale.quantity = quantity;
    sale.discount = discount;
    sale.total = calcTotal(sale.unitPrice, quantity, discount);
    copyText(sale.seller, NAME_SIZE, user.name);
    sale.date = today();

    Result saved = saveChanges(entry);
    if (saved.ok)
        saved.message = "Sold. Invoice " + to_string(sale.invoiceNumber) + ", total " + moneyText(sale.total) + ".";
    if (saved.ok && entry.product.isLow())
        saved.message += " Low stock: only " + to_string(entry.product.getQuantity()) + " left.";
    return saved;
}

Result Store::returnItems(int invoiceNumber, int quantity)
{
    if (!loggedIn)
        return makeResult(false, NOT_ALLOWED);
    Result recovered = recoverJournal();
    if (!recovered.ok)
        return recovered;

    // The invoice number gives the position directly.
    JournalEntry entry;
    Sale& sale = entry.sale;
    entry.salePosition = invoiceNumber - FIRST_INVOICE;
    if (entry.salePosition < 0 || !salesFile.readAt(entry.salePosition, sale) || !isValid(sale))
        return makeResult(false, "Invoice not found.");

    int remaining = sale.quantity - sale.returnedQuantity;
    if (quantity < 1 || quantity > remaining)
        return makeResult(false, "Return refused: " + to_string(remaining) + " item(s) can be returned from this invoice.");

    // The product may be deleted after the sale, but its record is still in the file.
    vector<Product> list = productsFile.readAll();
    entry.productPosition = search(list, sale.productId, true);
    if (entry.productPosition == -1)
        return makeResult(false, "The product record was not found.");
    entry.product = list[entry.productPosition];
    entry.product.setQuantity(entry.product.getQuantity() + quantity);

    double before = netTotal(sale);
    sale.returnedQuantity += quantity;
    Result saved = saveChanges(entry);
    if (saved.ok)
        saved.message = "Returned. Money back: " + moneyText(before - netTotal(sale)) + ".";
    return saved;
}

// ---------- Report ----------

// Puts the text between quotes, so a comma inside a name does not break the columns.
string csvText(const string& text)
{
    string result = "\"";
    for (char letter : text)
    {
        if (letter == '"')
            result += '"';          // a quote inside the text is written twice
        result += letter;
    }
    return result + "\"";
}

Result Store::exportReport() const
{
    if (!loggedIn || user.role == Role::Seller)
        return makeResult(false, NOT_ALLOWED);

    ofstream out("report.csv");
    vector<Product> products = activeProducts();
    vector<Sale> sales = validSales();
    sortProducts(products);

    out << "\xEF\xBB\xBF" << fixed << setprecision(2);      // the first 3 bytes tell Excel it is UTF-8
    out << "INVENTORY\nID,Name,Category,Price,Quantity,Minimum,Low stock\n";
    for (const Product& p : products)
    {
        string low = "No";
        if (p.isLow())
            low = "Yes";
        out << p.id << "," << csvText(p.name) << "," << csvText(p.category) << "," << p.price << ","
            << p.getQuantity() << "," << p.minQuantity << "," << low << "\n";
    }

    out << "\nSALES\nInvoice,Date,Product ID,Product,Unit price,Quantity,Discount %,Total,Returned,Net total,Seller\n";
    for (const Sale& s : sales)
        out << s.invoiceNumber << "," << dateText(s.date) << "," << s.productId << "," << csvText(s.productName) << ","
            << s.unitPrice << "," << s.quantity << "," << s.discount << "," << s.total << ","
            << s.returnedQuantity << "," << netTotal(s) << "," << csvText(s.seller) << "\n";
    out << "\nTotal sales after returns," << totalSales(sales) << "\n";

    out.close();
    if (!out.good())
        return makeResult(false, "Could not write report.csv. Close it if it is open in Excel.");
    return makeResult(true, "Saved in report.csv.");
}
