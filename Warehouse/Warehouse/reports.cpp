// reports.cpp
#include "reports.h"
#include "inventory.h"
#include "sales.h"
#include <fstream>
#include <iomanip>
#include <iostream>

// Total money after discounts and returns.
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

void showStatistics(const RecordFile<Product>& productsFile, const RecordFile<Sale>& salesFile)
{
    vector<Sale> sales = salesFile.readAll();
    int units = 0;
    int best = bestSeller(sales, units);

    cout << "\n--- Statistics ---\n" << fixed << setprecision(2)
         << "Total sales after returns: " << totalSales(sales) << "\n";
    if (best == -1)
    {
        cout << "Best-selling product: none yet\n";
    }
    else
    {
        cout << "Best-selling product: " << sales[best].productName << " (" << units << " sold)\n";
    }
    showLowStock(productsFile);
}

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

void exportReport(const RecordFile<Product>& productsFile, const RecordFile<Sale>& salesFile)
{
    ofstream out("report.csv");
    if (!out)
    {
        cout << "Error: could not write report.csv. Close it if it is open in Excel.\n";
        return;
    }

    vector<Product> products = activeProducts(productsFile.readAll());
    sortProducts(products);
    vector<Sale> sales = salesFile.readAll();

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
        if (isValid(sales[i]))
        {
            out << sales[i].invoiceNumber << "," << dateText(sales[i].date) << ","
                << sales[i].productId << "," << csvText(sales[i].productName) << ","
                << sales[i].unitPrice << "," << sales[i].quantity << ","
                << sales[i].discount << "," << sales[i].total << ","
                << sales[i].returnedQuantity << "," << netTotal(sales[i]) << ","
                << csvText(sales[i].seller) << "\n";
        }
    }
    out << "\nTotal sales after returns," << totalSales(sales) << "\n";

    out.close();
    if (out.good())
    {
        cout << "Saved in report.csv\n";
    }
    else
    {
        cout << "Error: report.csv is not complete.\n";
    }
}
