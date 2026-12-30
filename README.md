# Inventory and Sales System

## Abstract

This project is a C++ program that runs a small store. It keeps the list of products, sells them,
prints an invoice for each sale, accepts returns, and shows reports. Each person logs in with a role
(Admin, Manager or Seller), and the role decides what this person can do.

All the data is saved in binary files with fixed-size records, so nothing is lost when the program
closes. The program also protects a sale that stops in the middle, for example if the power goes off:
it completes the sale the next time it opens.

The project has two versions with **exactly the same logic**: a console version, which is the main one,
and a version with windows and buttons.

## What it looks like

| Sell: the total is calculated while typing | Inventory: low stock products are yellow |
|---|---|
| ![Sell page](images/sell.png) | ![Inventory page](images/inventory.png) |
| **Returns: choose an invoice** | **Reports: totals and low stock** |
| ![Returns page](images/returns.png) | ![Reports page](images/reports.png) |

The same sale in the console version. The program refuses to sell more than the stock:

```text
Product ID: 103
Mouse | price 250.00 | available 15
Quantity to sell: 100
Sale refused: the quantity must be 1 or more, and only 15 available.

Product ID: 103
Mouse | price 250.00 | available 15
Quantity to sell: 2
Discount % (0 for none): 10
Total: 450.00
Confirm the sale? (y/n): y
Sold. Invoice 1001, total 450.00.
```

## What it can do

- **Inventory:** add, edit, delete, search and sort products, with a warning when the stock is low.
- **Sales:** sell with a discount of up to 20%. Each sale has an invoice saved as a text file.
- **Returns:** return items by invoice number. The quantity goes back to the stock.
- **Reports:** total sales after returns, the best-selling product, and a `report.csv` file for Excel.
- **Input checks:** letters instead of numbers and negative prices are refused, and the program asks again.

| Role | Sell and return | Inventory and reports | Users |
|---|---|---|---|
| Admin | Yes | Yes | Adds and deletes Managers and Sellers |
| Manager | Yes | Yes | Adds and deletes Sellers |
| Seller | Yes | No | No |

## How the code is organized

```mermaid
flowchart TD
    A["main.cpp<br>console menus"] --> C
    B["ui.cpp<br>windows and buttons"] --> C
    C["store.h and store.cpp<br>the logic: users, products, sales, returns, reports"] --> D
    D["RecordFile.h<br>reads and writes the records"] --> E[("binary files<br>.dat")]
    T["types.h<br>Product, Sale, User, Date"] -.-> C
```

The screen files only show things and read the input. All the decisions are in `store.cpp`, so the two
versions always give the same result.

## How a sale works

```mermaid
flowchart TD
    A["The user enters the product ID and the quantity"] --> B{"Is the product found,<br>and is the stock enough?"}
    B -- No --> R["The sale is refused and nothing changes"]
    B -- Yes --> C["Write the full operation in journal.dat"]
    C --> D["Update the stock"]
    D --> E["Save the sale"]
    E --> F["Write the invoice file"]
    F --> G["Empty the journal: the sale is complete"]
```

If the program stops after the journal is written, it finds the unfinished operation the next time it
opens and completes it. The journal has the final quantity ("the stock is 7") and not "subtract 3", so
the stock is never reduced twice.

## C++ ideas used in the project

| Idea | Where |
|---|---|
| `enum class` and nested `struct` | `Role`, and the `Date` inside `Sale` and `Product` |
| Class with private data | The quantity in `Product` changes only through functions that check first |
| Binary files with direct access | `seekg` and `seekp` jump to one record, so the whole file is not written again |
| Templates | `RecordFile<T>` is written once and works with all the record types |
| Function overloading | `search` by ID or by text, and `isValid` for each record type |
| Default arguments | The discount in `sell`, and the sort order in `sortProducts` |
| Linear search and selection sort | `search` and `sortProducts` in `store.cpp` |

**Known limit:** passwords are saved without encryption, so use test passwords only.

## How to run it

You need Windows and Visual Studio with **Desktop development with C++**.

1. Click **Code**, then **Download ZIP**, and extract it to a folder with a short path.
2. Open `Warehouse/Warehouse.slnx` for the console version, or `WarehouseUI/WarehouseUI.vcxproj` for
   the version with windows.
3. Press **Ctrl + F5**. The first time, the program asks you to create the Admin account.

The projects use the `v145` build tools of Visual Studio 2026. If your version is older and Visual Studio
says that the build tools can not be found, right-click the project and choose **Retarget Projects**.
