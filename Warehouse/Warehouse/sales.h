// sales.h : selling, returns and invoices.
#ifndef SALES_H
#define SALES_H

#include <vector>
#include "RecordFile.h"
#include "types.h"
using namespace std;

double calcTotal(double unitPrice, int quantity, double discount = 0);
double netTotal(const Sale& sale);
int findSale(const vector<Sale>& list, int invoiceNumber);

// Completes an operation that stopped in the middle.
// Returns false if there is one and it still can not be completed.
bool recoverJournal(RecordFile<Product>& productsFile, RecordFile<Sale>& salesFile,
                    RecordFile<JournalEntry>& journalFile);

void sellMenu(RecordFile<Product>& productsFile, RecordFile<Sale>& salesFile,
              RecordFile<JournalEntry>& journalFile, const User& currentUser);

#endif
