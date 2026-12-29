// store.cpp
#include "store.h"
#include <fstream>
#include <iomanip>
#include <sstream>

static Result success(const string& message)
{
    Result result;
    result.ok = true;
    result.message = message;
    return result;
}

static Result failure(const string& message)
{
    Result result;
    result.ok = false;
    result.message = message;
    return result;
}

string moneyText(double value)
{
    ostringstream out;
    out << fixed << setprecision(2) << value;
    return out.str();
}

string invoiceFileName(int invoiceNumber)
{
    return "invoice_" + to_string(invoiceNumber) + ".txt";
}

// ---------- Search and sort ----------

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
    for (int i = 0; i < (int)sales.size(); i++)
    {
        if (isValid(sales[i]))
        {
            sum = sum + netTotal(sales[i]);
        }
    }
    return sum;
}

// Units of one product that were sold and not returned.
static int unitsOf(const vector<Sale>& sales, int productId)
{
    int units = 0;
    for (int i = 0; i < (int)sales.size(); i++)
    {
        if (isValid(sales[i]) && sales[i].productId == productId)
        {
            units = units + sales[i].quantity - sales[i].returnedQuantity;
        }
    }
    return units;
}

// Returns the position of a sale of the best-selling product, or -1 if nothing was sold.
int bestSeller(const vector<Sale>& sales, int& unitsSold)
{
    int best = -1;
    unitsSold = 0;
    for (int i = 0; i < (int)sales.size(); i++)
    {
        if (isValid(sales[i]))
        {
            int units = unitsOf(sales, sales[i].productId);
            if (units > unitsSold)
            {
                unitsSold = units;
                best = i;
            }
        }
    }
    return best;
}

// ---------- Start ----------

Store::Store()
    : productsFile("products.dat"), usersFile("users.dat"),
      salesFile("sales.dat"), journalFile("journal.dat")
{
    loggedIn = false;
}

string Store::startupWarnings()
{
    string text;
    int damaged = productsFile.countDamaged() + usersFile.countDamaged() + salesFile.countDamaged();
    if (damaged > 0)
    {
        text = to_string(damaged) + " damaged record(s) in the files will be ignored. ";
    }
    return text + recoverJournal().message;
}

bool Store::hasAdmin() const
{
    vector<User> list = activeUsers();
    bool found = false;
    for (int i = 0; i < (int)list.size() && !found; i++)
    {
        found = list[i].role == Role::Admin;
    }
    return found;
}

// ---------- Users ----------

// Linear search: returns the position of the active user, or -1.
static int findUser(const vector<User>& list, const string& name)
{
    int position = -1;
    for (int i = 0; i < (int)list.size() && position == -1; i++)
    {
        if (isValid(list[i]) && list[i].active && list[i].name == name)
        {
            position = i;
        }
    }
    return position;
}

static Result checkText(const string& label, const string& text, int size)
{
    if (text == "")
    {
        return failure(label + " can not be empty.");
    }
    if ((int)text.length() > size - 1)
    {
        return failure(label + " is too long. The maximum is " + to_string(size - 1) + " letters.");
    }
    return success("");
}

static Result saveNewUser(RecordFile<User>& usersFile, const string& name, const string& password, Role role)
{
    Result check = checkText("User name", name, NAME_SIZE);
    if (check.ok)
    {
        check = checkText("Password", password, PASSWORD_SIZE);
    }
    if (!check.ok)
    {
        return check;
    }
    if (findUser(usersFile.readAll(), name) != -1)
    {
        return failure("This user name is already used.");
    }

    User user;
    copyText(user.name, NAME_SIZE, name);
    copyText(user.password, PASSWORD_SIZE, password);
    user.role = role;
    if (!usersFile.append(user))
    {
        return failure("Could not write the users file.");
    }
    return success(roleName(role) + " " + name + " was added.");
}

Result Store::createFirstAdmin(const string& name, const string& password)
{
    if (hasAdmin())
    {
        return failure("There is already an Admin.");
    }
    return saveNewUser(usersFile, name, password, Role::Admin);
}

Result Store::login(const string& name, const string& password)
{
    vector<User> list = usersFile.readAll();
    int position = findUser(list, name);
    if (position == -1 || list[position].password != password)
    {
        return failure("Wrong user name or password.");
    }
    currentUser = list[position];
    loggedIn = true;
    return success("Welcome, " + name + ".");
}

void Store::logout()
{
    currentUser = User();
    loggedIn = false;
}

bool Store::confirmPassword(const string& password) const
{
    return loggedIn && currentUser.password == password;
}

const User& Store::user() const
{
    return currentUser;
}

// Admin manages Managers and Sellers. Manager manages Sellers only.
// Nobody manages an Admin, so the Admin account can not be deleted.
bool canManage(Role current, Role target)
{
    if (current == Role::Admin)
    {
        return target != Role::Admin;
    }
    return current == Role::Manager && target == Role::Seller;
}

bool Store::canUseInventory() const
{
    return loggedIn && currentUser.role != Role::Seller;
}

vector<User> Store::activeUsers() const
{
    vector<User> all = usersFile.readAll();
    vector<User> result;
    for (int i = 0; i < (int)all.size(); i++)
    {
        if (isValid(all[i]) && all[i].active)
        {
            result.push_back(all[i]);
        }
    }
    return result;
}

Result Store::addUser(const string& name, const string& password, Role role)
{
    if (!loggedIn || !canManage(currentUser.role, role))
    {
        return failure("You are not allowed to add a " + roleName(role) + ".");
    }
    return saveNewUser(usersFile, name, password, role);
}

Result Store::deleteUser(const string& name)
{
    vector<User> list = usersFile.readAll();
    int position = findUser(list, name);
    if (position == -1)
    {
        return failure("User not found.");
    }
    if (!loggedIn || !canManage(currentUser.role, list[position].role))
    {
        return failure("You are not allowed to delete this user.");
    }

    User user = list[position];
    user.active = false;
    if (!usersFile.writeAt(position, user))
    {
        return failure("Could not write the users file.");
    }
    return success(name + " was deleted.");
}

// ---------- Products ----------

vector<Product> Store::activeProducts() const
{
    vector<Product> all = productsFile.readAll();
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

vector<Product> Store::lowProducts() const
{
    vector<Product> active = activeProducts();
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

Result Store::checkProduct(const Product& product) const
{
    if (!canUseInventory())
    {
        return failure("Sellers can not change the inventory.");
    }
    if (product.id < 1)
    {
        return failure("The product ID must be more than 0.");
    }
    if (!(product.price >= 0.01 && product.price <= MAX_PRICE))
    {
        return failure("The price must be from 0.01 to " + moneyText(MAX_PRICE) + ".");
    }
    if (product.getQuantity() > MAX_QUANTITY || product.minQuantity < 0 || product.minQuantity > MAX_QUANTITY)
    {
        return failure("Quantities must be from 0 to " + to_string(MAX_QUANTITY) + ".");
    }
    if (!isValid(product))
    {
        return failure("The product details are not complete.");
    }
    return success("");
}

Result Store::addProduct(Product product)
{
    product.active = true;
    product.price = roundMoney(product.price);
    product.dateAdded = today();

    Result check = checkProduct(product);
    if (!check.ok)
    {
        return check;
    }
    // The ID of a deleted product can not be used again, because old invoices use it.
    if (search(productsFile.readAll(), product.id, true) != -1)
    {
        return failure("This product ID is already used.");
    }
    if (!productsFile.append(product))
    {
        return failure("Could not write the products file.");
    }
    return success(string(product.name) + " was added.");
}

Result Store::updateProduct(const Product& changed)
{
    // An unfinished sale must be completed first. If not, completing it later
    // would overwrite this edit.
    Result recovered = recoverJournal();
    if (!recovered.ok)
    {
        return recovered;
    }

    vector<Product> list = productsFile.readAll();
    int position = search(list, changed.id);
    if (position == -1)
    {
        return failure("Product not found.");
    }

    Product product = changed;
    product.active = true;
    product.price = roundMoney(product.price);
    product.dateAdded = list[position].dateAdded;
    Result check = checkProduct(product);
    if (!check.ok)
    {
        return check;
    }
    // Only this record is written again, not the whole file.
    if (!productsFile.writeAt(position, product))
    {
        return failure("Could not write the products file.");
    }
    return success(string(product.name) + " was updated.");
}

Result Store::deleteProduct(int id)
{
    if (!canUseInventory())
    {
        return failure("Sellers can not change the inventory.");
    }
    Result recovered = recoverJournal();
    if (!recovered.ok)
    {
        return recovered;
    }

    vector<Product> list = productsFile.readAll();
    int position = search(list, id);
    if (position == -1)
    {
        return failure("Product not found.");
    }

    Product product = list[position];
    product.active = false;         // the record stays in its place
    if (!productsFile.writeAt(position, product))
    {
        return failure("Could not write the products file.");
    }
    return success(string(product.name) + " was deleted.");
}

// ---------- Journal ----------

static bool writeInvoice(const Sale& sale)
{
    ofstream out(invoiceFileName(sale.invoiceNumber));
    if (!out)
    {
        return false;
    }
    out << fixed << setprecision(2);
    out << "INVOICE " << sale.invoiceNumber << "\n"
        << "Date:       " << dateText(sale.date) << "\n"
        << "Seller:     " << sale.seller << "\n"
        << "--------------------------------\n"
        << "Product:    " << sale.productName << " (ID " << sale.productId << ")\n"
        << "Unit price: " << sale.unitPrice << "\n"
        << "Quantity:   " << sale.quantity << "\n"
        << "Subtotal:   " << calcTotal(sale.unitPrice, sale.quantity) << "\n"
        << "Discount:   " << sale.discount << "%\n"
        << "TOTAL:      " << sale.total << "\n";
    if (sale.returnedQuantity > 0)
    {
        out << "--------------------------------\n"
            << "Returned:   " << sale.returnedQuantity << "\n"
            << "NET TOTAL:  " << netTotal(sale) << "\n";
    }
    out.close();
    return out.good();
}

// Writes final values in known places, so doing it twice gives the same result as once.
bool Store::applyEntry(JournalEntry entry)
{
    if (!productsFile.writeAt(entry.productPosition, entry.product)
        || !salesFile.writeAt(entry.salePosition, entry.sale)
        || !writeInvoice(entry.sale))
    {
        return false;
    }
    entry.state = JournalState::Empty;
    return journalFile.writeAt(0, entry);
}

// The only place that saves a sale or a return.
// Both change two files, so both write in the journal first.
Result Store::saveChanges(JournalEntry entry)
{
    entry.state = JournalState::Empty;
    bool ready = journalFile.writeAt(0, entry);
    if (ready)
    {
        // From here the operation must be completed, now or when the program opens again.
        entry.state = JournalState::Pending;
        ready = journalFile.writeAt(0, entry);
    }
    if (!ready)
    {
        return failure("Could not write journal.dat. The operation was not done.");
    }
    if (!applyEntry(entry))
    {
        return failure("A file could not be written. The operation will be completed later. Do not enter it again.");
    }
    return success("");
}

// Completes an operation that stopped in the middle.
// Fails only if there is one and it still can not be completed.
Result Store::recoverJournal()
{
    JournalEntry entry;
    if (!journalFile.readAt(0, entry) || entry.state != JournalState::Pending)
    {
        return success("");         // nothing is unfinished
    }
    if (!isValid(entry) || entry.productPosition >= productsFile.count()
        || entry.salePosition > salesFile.count())
    {
        if (!journalFile.writeAt(0, JournalEntry()))
        {
            return failure("journal.dat is damaged and can not be written.");
        }
        return success("journal.dat was damaged and was ignored.");
    }

    string invoice = "Invoice " + to_string(entry.sale.invoiceNumber);
    if (!applyEntry(entry))
    {
        return failure(invoice + " is not complete, because a file can not be written. Try again later.");
    }
    return success("Recovered: " + invoice + " was completed.");
}

// ---------- Sales ----------

vector<Sale> Store::validSales() const
{
    vector<Sale> all = salesFile.readAll();
    vector<Sale> result;
    for (int i = 0; i < (int)all.size(); i++)
    {
        if (isValid(all[i]))
        {
            result.push_back(all[i]);
        }
    }
    return result;
}

Result Store::sell(int productId, int quantity, double discount)
{
    if (!loggedIn)
    {
        return failure("Login first.");
    }
    Result recovered = recoverJournal();
    if (!recovered.ok)
    {
        return recovered;
    }

    vector<Product> list = productsFile.readAll();
    int position = search(list, productId);
    if (position == -1)
    {
        return failure("Product not found.");
    }
    if (quantity < 1)
    {
        return failure("The quantity must be more than 0.");
    }
    if (!(discount >= 0 && discount <= MAX_DISCOUNT))
    {
        return failure("The discount must be from 0 to " + moneyText(MAX_DISCOUNT) + "%.");
    }

    Product product = list[position];       // a copy, nothing is saved yet
    if (!product.sell(quantity))
    {
        return failure("Sale refused: only " + to_string(product.getQuantity()) + " available.");
    }

    JournalEntry entry;
    entry.productPosition = position;
    entry.product = product;
    entry.salePosition = salesFile.count();
    entry.sale.invoiceNumber = FIRST_INVOICE + entry.salePosition;
    entry.sale.productId = product.id;
    copyText(entry.sale.productName, NAME_SIZE, product.name);
    entry.sale.unitPrice = product.price;
    entry.sale.quantity = quantity;
    entry.sale.discount = discount;
    entry.sale.total = calcTotal(product.price, quantity, discount);
    copyText(entry.sale.seller, NAME_SIZE, currentUser.name);
    entry.sale.date = today();

    Result saved = saveChanges(entry);
    if (saved.ok)
    {
        saved.message = "Sold. Invoice " + to_string(entry.sale.invoiceNumber)
                      + ", total " + moneyText(entry.sale.total) + ".";
        if (product.isLow())
        {
            saved.message += " Low stock: only " + to_string(product.getQuantity()) + " left.";
        }
    }
    return saved;
}

Result Store::returnItems(int invoiceNumber, int quantity)
{
    if (!loggedIn)
    {
        return failure("Login first.");
    }
    Result recovered = recoverJournal();
    if (!recovered.ok)
    {
        return recovered;
    }

    vector<Sale> sales = salesFile.readAll();
    int salePosition = -1;
    for (int i = 0; i < (int)sales.size() && salePosition == -1; i++)
    {
        if (isValid(sales[i]) && sales[i].invoiceNumber == invoiceNumber)
        {
            salePosition = i;
        }
    }
    if (salePosition == -1)
    {
        return failure("Invoice not found.");
    }

    Sale sale = sales[salePosition];
    int remaining = sale.quantity - sale.returnedQuantity;
    if (remaining == 0)
    {
        return failure("Return refused: everything in this invoice was already returned.");
    }
    if (quantity < 1 || quantity > remaining)
    {
        return failure("Return refused: the quantity must be from 1 to " + to_string(remaining) + ".");
    }

    // The product may be deleted after the sale, but its record is still in the file.
    vector<Product> products = productsFile.readAll();
    int productPosition = search(products, sale.productId, true);
    if (productPosition == -1)
    {
        return failure("The product record was not found.");
    }

    Product product = products[productPosition];
    product.addStock(quantity);
    double before = netTotal(sale);
    sale.returnedQuantity = sale.returnedQuantity + quantity;

    JournalEntry entry;
    entry.productPosition = productPosition;
    entry.product = product;
    entry.salePosition = salePosition;
    entry.sale = sale;
    Result saved = saveChanges(entry);
    if (saved.ok)
    {
        saved.message = "Returned. Money back: " + moneyText(before - netTotal(sale)) + ".";
    }
    return saved;
}

// ---------- Report ----------

// Puts the text between quotes, so a comma inside a name does not break the columns.
static string csvText(const string& text)
{
    string result = "\"";
    for (int i = 0; i < (int)text.length(); i++)
    {
        if (text[i] == '"')
        {
            result = result + '"';
        }
        result = result + text[i];
    }
    return result + "\"";
}

Result Store::exportReport() const
{
    if (!canUseInventory())
    {
        return failure("Sellers can not export the report.");
    }
    ofstream out("report.csv");
    if (!out)
    {
        return failure("Could not write report.csv. Close it if it is open in Excel.");
    }

    vector<Product> products = activeProducts();
    sortProducts(products);
    vector<Sale> sales = validSales();

    out << "\xEF\xBB\xBF";          // tells Excel that the text is UTF-8 (for Arabic names)
    out << fixed << setprecision(2);
    out << "INVENTORY\nID,Name,Category,Price,Quantity,Minimum,Low stock\n";
    for (int i = 0; i < (int)products.size(); i++)
    {
        string low = "No";
        if (products[i].isLow())
        {
            low = "Yes";
        }
        out << products[i].id << "," << csvText(products[i].name) << ","
            << csvText(products[i].category) << "," << products[i].price << ","
            << products[i].getQuantity() << "," << products[i].minQuantity << "," << low << "\n";
    }

    out << "\nSALES\nInvoice,Date,Product ID,Product,Unit price,Quantity,Discount %,Total,Returned,Net total,Seller\n";
    for (int i = 0; i < (int)sales.size(); i++)
    {
        out << sales[i].invoiceNumber << "," << dateText(sales[i].date) << ","
            << sales[i].productId << "," << csvText(sales[i].productName) << ","
            << sales[i].unitPrice << "," << sales[i].quantity << ","
            << sales[i].discount << "," << sales[i].total << ","
            << sales[i].returnedQuantity << "," << netTotal(sales[i]) << ","
            << csvText(sales[i].seller) << "\n";
    }
    out << "\nTotal sales after returns," << totalSales(sales) << "\n";
    out.close();
    if (!out.good())
    {
        return failure("report.csv is not complete.");
    }
    return success("Saved in report.csv.");
}
