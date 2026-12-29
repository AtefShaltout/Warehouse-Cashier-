// sales.cpp
#include "sales.h"
#include "input.h"
#include "inventory.h"
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>

// For the demo only: true makes the program stop in the middle of a sale or a return.
// Open the program again and it completes the operation from the journal.
const bool CRASH_TEST = false;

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

// Linear search: returns the position of the invoice, or -1.
int findSale(const vector<Sale>& list, int invoiceNumber)
{
    int position = -1;
    for (int i = 0; i < (int)list.size() && position == -1; i++)
    {
        if (isValid(list[i]) && list[i].invoiceNumber == invoiceNumber)
        {
            position = i;
        }
    }
    return position;
}

static string invoiceFileName(const Sale& sale)
{
    return "invoice_" + to_string(sale.invoiceNumber) + ".txt";
}

static bool writeInvoice(const Sale& sale)
{
    ofstream out(invoiceFileName(sale));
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

// Steps 4 to 7 of an operation. It writes final values in known places,
// so doing it twice gives the same result as doing it once.
static bool applyEntry(RecordFile<Product>& productsFile, RecordFile<Sale>& salesFile,
                       RecordFile<JournalEntry>& journalFile, JournalEntry entry,
                       bool stopInMiddle = false)
{
    if (!productsFile.writeAt(entry.productPosition, entry.product))    // step 4
    {
        return false;
    }
    if (stopInMiddle)
    {
        cout << "\n[CRASH TEST] Stopped after the stock changed and before the sale was saved.\n";
        exit(1);
    }
    if (!salesFile.writeAt(entry.salePosition, entry.sale))             // step 5
    {
        return false;
    }
    if (!writeInvoice(entry.sale))                                      // step 6
    {
        return false;
    }
    entry.state = JournalState::Empty;                                  // step 7
    return journalFile.writeAt(0, entry);
}

// The only place that saves a sale or a return.
// Both change two files, so both write in the journal first.
static bool saveChanges(RecordFile<Product>& productsFile, RecordFile<Sale>& salesFile,
                        RecordFile<JournalEntry>& journalFile, JournalEntry entry)
{
    // Step 2: write the details. If we stop here, the entry is still Empty and is ignored.
    entry.state = JournalState::Empty;
    bool ready = journalFile.writeAt(0, entry);

    // Step 3: from here the operation must be completed, now or when the program opens again.
    if (ready)
    {
        entry.state = JournalState::Pending;
        ready = journalFile.writeAt(0, entry);
    }
    if (!ready)
    {
        cout << "Error: could not write journal.dat. The operation was not done.\n";
        return false;
    }

    if (!applyEntry(productsFile, salesFile, journalFile, entry, CRASH_TEST))
    {
        cout << "Error: a file could not be written. The operation is saved in the journal\n"
             << "and will be completed later. Do not enter it again.\n";
        return false;
    }
    return true;
}

bool recoverJournal(RecordFile<Product>& productsFile, RecordFile<Sale>& salesFile,
                    RecordFile<JournalEntry>& journalFile)
{
    JournalEntry entry;
    if (!journalFile.readAt(0, entry) || entry.state != JournalState::Pending)
    {
        return true;                // nothing is unfinished
    }

    if (!isValid(entry) || entry.productPosition >= productsFile.count()
        || entry.salePosition > salesFile.count())
    {
        cout << "Warning: journal.dat is damaged and will be ignored.\n";
        return journalFile.writeAt(0, JournalEntry());
    }

    if (!applyEntry(productsFile, salesFile, journalFile, entry))
    {
        cout << "Invoice " << entry.sale.invoiceNumber
             << " is not complete, because a file can not be written. Try again later.\n";
        return false;
    }
    cout << "Recovered: invoice " << entry.sale.invoiceNumber << " was completed.\n";
    return true;
}

static void sellProduct(RecordFile<Product>& productsFile, RecordFile<Sale>& salesFile,
                        RecordFile<JournalEntry>& journalFile, const User& currentUser)
{
    if (!recoverJournal(productsFile, salesFile, journalFile))
    {
        return;                     // finish the old operation first
    }

    vector<Product> list = productsFile.readAll();
    int position = search(list, readInt("Product ID: ", 1, 99999999));
    if (position == -1)
    {
        cout << "Product not found.\n";
        return;
    }

    Product product = list[position];       // a copy, nothing is saved yet
    cout << fixed << setprecision(2);
    cout << product.name << " | price " << product.price
         << " | available " << product.getQuantity() << "\n";

    int quantity = readInt("Quantity to sell: ", 1, MAX_QUANTITY);
    if (!product.sell(quantity))
    {
        cout << "Sale refused: only " << product.getQuantity() << " available.\n";
        return;
    }

    int salePosition = salesFile.count();
    Sale sale;
    sale.invoiceNumber = FIRST_INVOICE + salePosition;
    sale.productId = product.id;
    copyText(sale.productName, NAME_SIZE, product.name);
    sale.unitPrice = product.price;
    sale.quantity = quantity;
    sale.discount = readDouble("Discount % (0 for none): ", 0, MAX_DISCOUNT);
    sale.total = calcTotal(sale.unitPrice, sale.quantity, sale.discount);
    copyText(sale.seller, NAME_SIZE, currentUser.name);
    sale.date = today();

    cout << "Total: " << sale.total << "\n";
    if (!readYesNo("Confirm the sale?"))
    {
        cout << "Sale cancelled.\n";
        return;
    }

    JournalEntry entry;
    entry.productPosition = position;
    entry.product = product;
    entry.salePosition = salePosition;
    entry.sale = sale;
    if (saveChanges(productsFile, salesFile, journalFile, entry))
    {
        cout << "Sold. Invoice number: " << sale.invoiceNumber << "\n";
        if (product.isLow())
        {
            cout << "*** WARNING: low stock, only " << product.getQuantity() << " left ***\n";
        }
    }
}

static void returnProduct(RecordFile<Product>& productsFile, RecordFile<Sale>& salesFile,
                          RecordFile<JournalEntry>& journalFile)
{
    if (!recoverJournal(productsFile, salesFile, journalFile))
    {
        return;                     // finish the old operation first
    }

    vector<Sale> sales = salesFile.readAll();
    int salePosition = findSale(sales, readInt("Invoice number: ", 1, 99999999));
    if (salePosition == -1)
    {
        cout << "Invoice not found.\n";
        return;
    }

    Sale sale = sales[salePosition];
    int remaining = sale.quantity - sale.returnedQuantity;
    cout << sale.productName << " | sold " << sale.quantity
         << " | already returned " << sale.returnedQuantity << "\n";
    if (remaining == 0)
    {
        cout << "Return refused: everything in this invoice was already returned.\n";
        return;
    }

    // The product may be deleted after the sale, but its record is still in the file.
    vector<Product> products = productsFile.readAll();
    int productPosition = search(products, sale.productId, true);
    if (productPosition == -1)
    {
        cout << "Error: the product record was not found.\n";
        return;
    }

    int quantity = readInt("Quantity to return: ", 1, MAX_QUANTITY);
    if (quantity > remaining)
    {
        cout << "Return refused: the maximum is " << remaining << ".\n";
        return;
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
    if (saveChanges(productsFile, salesFile, journalFile, entry))
    {
        cout << fixed << setprecision(2)
             << "Returned. Money back: " << before - netTotal(sale) << "\n";
    }
}

void sellMenu(RecordFile<Product>& productsFile, RecordFile<Sale>& salesFile,
              RecordFile<JournalEntry>& journalFile, const User& currentUser)
{
    int choice = 0;
    do
    {
        cout << "\n--- Sell ---\n"
             << "1. New sale\n"
             << "2. Return\n"
             << "3. Show products\n"
             << "0. Back\n";
        choice = readInt("Choice: ", 0, 3);
        switch (choice)
        {
        case 1:
            sellProduct(productsFile, salesFile, journalFile, currentUser);
            break;
        case 2:
            returnProduct(productsFile, salesFile, journalFile);
            break;
        case 3:
        {
            vector<Product> list = activeProducts(productsFile.readAll());
            sortProducts(list);
            printProducts(list);
            break;
        }
        }
    } while (choice != 0);
}
