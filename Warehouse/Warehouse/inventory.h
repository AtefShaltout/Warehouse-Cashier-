// inventory.h : products, searching and sorting.
#ifndef INVENTORY_H
#define INVENTORY_H

#include <string>
#include <vector>
#include "RecordFile.h"
#include "types.h"
using namespace std;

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

vector<Product> activeProducts(const vector<Product>& all);
vector<Product> lowProducts(const vector<Product>& all);
void printProducts(const vector<Product>& list);
void showLowStock(const RecordFile<Product>& productsFile);

void inventoryMenu(RecordFile<Product>& productsFile, const RecordFile<Sale>& salesFile);

#endif
