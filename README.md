# Inventory and Sales System

A C++ program that manages the products, sales and users of a small store.
All the data is saved in binary files, so it is still there after the program closes.

There are two versions. They share the same logic files, and only the screen file is different:

| Version | Folder | Screen file |
|---|---|---|
| Console (the main version) | `Warehouse` | `main.cpp` |
| Windows with buttons | `WarehouseUI` | `ui.cpp` |

## Features

- **Users:** login with a name and a password, and three roles with different permissions.
- **Inventory:** add, edit, delete, search and sort products, with a warning when the stock is low.
- **Sales:** sell with a discount of up to 20%. Each sale has an invoice saved as a text file.
- **Returns:** return items by invoice number. The quantity goes back to the stock.
- **Reports:** total sales after returns, the best-selling product, and a `report.csv` file for Excel.
- **Input checks:** letters instead of numbers, negative prices, and selling more than the stock are all refused.

| Role | Sell and return | Inventory and reports | Users |
|---|---|---|---|
| Admin | Yes | Yes | Adds and deletes Managers and Sellers |
| Manager | Yes | Yes | Adds and deletes Sellers |
| Seller | Yes | No | No |

## How to run

You need Windows and Visual Studio with **Desktop development with C++**.

1. Click **Code**, then **Download ZIP**, and extract it to a folder with a short path.
2. Console version: open `Warehouse/Warehouse.slnx`. Windows version: open `WarehouseUI/WarehouseUI.vcxproj`.
3. Press **Ctrl + F5**.
4. The first time, the program asks you to create the Admin account.

The projects use the `v145` build tools of Visual Studio 2026. If your version is older and
Visual Studio says that the build tools can not be found, right-click the project and choose
**Retarget Projects**.

## Code structure

| File | What it does |
|---|---|
| `types.h` | The records: `Product`, `Sale`, `User`, `Date` and `JournalEntry` |
| `RecordFile.h` | One template class that reads and writes any binary file of fixed-size records |
| `store.h`, `store.cpp` | The logic: users, products, search, sort, sales, returns and reports |
| `main.cpp` or `ui.cpp` | The screen: shows the menus or windows and calls the logic |

## Main ideas in the code

- **Fixed-size records:** the program jumps to one record with `seekg` or `seekp` and changes only that
  record, without writing the whole file again.
- **Private quantity:** the quantity of a `Product` is private. It changes only through functions that
  check first, so it can not become negative.
- **Linear search and selection sort:** `search` is overloaded, by ID or by text. Products can be sorted
  by category then price, name, ID, price or quantity.
- **Soft delete:** a deleted record is marked as not active, so the old invoices still work.
- **Journal:** a sale changes more than one file. The full operation is written in `journal.dat` first.
  If the program stops in the middle, it completes the sale the next time it opens.

### Try the journal

1. In `store.cpp`, change `CRASH_TEST` to `true` and run the program.
2. Make a sale. The program stops in the middle of it.
3. Open the program again. It shows `Recovered: Invoice ... was completed.`
4. Change `CRASH_TEST` back to `false`.

## Data files

The program creates these files by itself, and they are not uploaded here:
`products.dat`, `users.dat`, `sales.dat`, `journal.dat`, `invoice_*.txt` and `report.csv`.

**Known limit:** passwords are saved without encryption, so use test passwords only.
