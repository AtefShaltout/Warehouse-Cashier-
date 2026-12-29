// reports.h : statistics and the CSV report.
#ifndef REPORTS_H
#define REPORTS_H

#include <vector>
#include "RecordFile.h"
#include "types.h"
using namespace std;

double totalSales(const vector<Sale>& sales);
int bestSeller(const vector<Sale>& sales, int& unitsSold);

void showStatistics(const RecordFile<Product>& productsFile, const RecordFile<Sale>& salesFile);
void exportReport(const RecordFile<Product>& productsFile, const RecordFile<Sale>& salesFile);

#endif
