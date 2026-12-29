// main.cpp : the windows, buttons and tables. The logic is in store.cpp.
// It uses only the Windows API (windows.h), which comes with Visual Studio.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "store.h"
using namespace std;

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// ---------- Constants ----------

enum Page
{
    PAGE_LOGIN,
    PAGE_SELL,
    PAGE_RETURNS,
    PAGE_INVENTORY,
    PAGE_REPORTS,
    PAGE_USERS,
    PAGE_PASSWORD,
    PAGE_COUNT
};

enum ControlId
{
    ID_NAV_FIRST = 100,         // ID_NAV_FIRST + page
    ID_LOGOUT = 120,
    ID_STATUS,

    ID_LOGIN_NAME = 200, ID_LOGIN_PASSWORD, ID_LOGIN_BUTTON,
    ID_PASS_EDIT, ID_PASS_BUTTON,

    ID_SELL_SEARCH = 300, ID_SELL_LIST, ID_SELL_PRODUCT, ID_SELL_INFO, ID_SELL_QUANTITY,
    ID_SELL_DISCOUNT, ID_SELL_TOTAL, ID_SELL_BUTTON,

    ID_RET_SEARCH = 400, ID_RET_LIST, ID_RET_PRODUCT, ID_RET_INFO, ID_RET_QUANTITY,
    ID_RET_BUTTON, ID_RET_OPEN,

    ID_INV_MODE = 500, ID_INV_FROM, ID_INV_TO, ID_INV_SORT, ID_INV_LIST,
    ID_INV_ID, ID_INV_NAME, ID_INV_CATEGORY, ID_INV_PRICE, ID_INV_QUANTITY, ID_INV_MIN,
    ID_INV_ADD, ID_INV_SAVE, ID_INV_DELETE, ID_INV_CLEAR,

    ID_REP_SALES = 600, ID_REP_BEST, ID_REP_PRODUCTS, ID_REP_LOW, ID_REP_LIST, ID_REP_EXPORT,

    ID_USER_LIST = 700, ID_USER_NAME, ID_USER_PASSWORD, ID_USER_ROLE, ID_USER_ADD, ID_USER_DELETE
};

const COLORREF COLOR_BACK = RGB(243, 245, 249);
const COLORREF COLOR_SIDE = RGB(30, 41, 59);
const COLORREF COLOR_SIDE_ACTIVE = RGB(51, 65, 92);
const COLORREF COLOR_CARD = RGB(255, 255, 255);
const COLORREF COLOR_LINE = RGB(221, 226, 235);
const COLORREF COLOR_DARK = RGB(31, 41, 55);
const COLORREF COLOR_MUTED = RGB(100, 110, 125);
const COLORREF COLOR_BLUE = RGB(37, 99, 235);
const COLORREF COLOR_RED = RGB(200, 38, 38);
const COLORREF COLOR_GREEN = RGB(21, 128, 61);
const COLORREF COLOR_GRAY = RGB(100, 116, 139);
const COLORREF COLOR_LOW = RGB(255, 240, 200);

const int WIDTH = 1080;
const int HEIGHT = 640;
const int SIDE = 200;

// ---------- State of the window ----------

Store store;
HWND window = NULL;
double scale = 1;               // for screens with 125%, 150%...
Page currentPage = PAGE_LOGIN;
Page pageAfterPassword = PAGE_INVENTORY;
int passwordAttempts = 3;
bool filling = false;           // true while the code (not the user) changes the controls

int sellProductId = 0;          // the selected row in each table, 0 means nothing
int returnInvoice = 0;
int editProductId = 0;
string selectedUser;

vector<HWND> pageControls[PAGE_COUNT];
vector<HWND> navButtons;
map<HWND, COLORREF> colors;     // text color of labels, back color of buttons
HFONT fontNormal, fontBold, fontTitle, fontBig;
HBRUSH brushBack, brushCard;

void openPage(Page page);

// ---------- Text helpers ----------

int S(int value)
{
    return (int)(value * scale + 0.5);
}

wstring wide(const string& text)
{
    int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.length(), NULL, 0);
    wstring result(size, L'\0');
    if (size > 0)
    {
        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.length(), &result[0], size);
    }
    return result;
}

string narrow(const wstring& text)
{
    int size = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.length(), NULL, 0, NULL, NULL);
    string result(size, '\0');
    if (size > 0)
    {
        WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.length(), &result[0], size, NULL, NULL);
    }
    return result;
}

string trim(const string& text)
{
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos)
    {
        return "";
    }
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

HWND control(int id)
{
    return GetDlgItem(window, id);
}

string getText(int id)
{
    int length = GetWindowTextLengthW(control(id));
    wstring text(length + 1, L'\0');
    length = GetWindowTextW(control(id), &text[0], length + 1);
    text.resize(length);
    return trim(narrow(text));
}

void setText(int id, const string& text)
{
    SetWindowTextW(control(id), wide(text).c_str());
}

// Reads the whole text as one number. "5abc" and "" are refused.
template <class T>
bool parseNumber(const string& text, T& value)
{
    istringstream in(text);
    char extra;
    return (in >> value) && !(in >> extra);
}

void showStatus(const string& text, bool ok = true)
{
    HWND label = control(ID_STATUS);
    colors[label] = ok ? COLOR_GREEN : COLOR_RED;
    setText(ID_STATUS, text);
    InvalidateRect(label, NULL, TRUE);
}

void showResult(const Result& result)
{
    showStatus(result.message, result.ok);
}

bool ask(const string& question)
{
    return MessageBoxW(window, wide(question).c_str(), L"Warehouse", MB_YESNO | MB_ICONQUESTION) == IDYES;
}

// ---------- Creating controls ----------

HWND addControl(int page, const wchar_t* type, const wstring& text, DWORD style,
                int x, int y, int w, int h, int id, HFONT font = NULL, DWORD border = 0)
{
    HWND handle = CreateWindowExW(border, type, text.c_str(), WS_CHILD | style, S(x), S(y), S(w), S(h),
                                  window, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(handle, WM_SETFONT, (WPARAM)(font ? font : fontNormal), TRUE);
    if (page >= 0)
    {
        pageControls[page].push_back(handle);
    }
    return handle;
}

HWND addLabel(int page, const wstring& text, int x, int y, int w, int h, int id = 0,
              COLORREF color = COLOR_DARK, HFONT font = NULL)
{
    HWND handle = addControl(page, L"STATIC", text, SS_LEFT | SS_NOPREFIX, x, y, w, h, id, font);
    colors[handle] = color;
    return handle;
}

HWND addEdit(int page, int id, int x, int y, int w, const wchar_t* hint = L"", DWORD style = 0)
{
    HWND handle = addControl(page, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL | style, x, y, w, 28, id,
                             NULL, WS_EX_CLIENTEDGE);
    SendMessageW(handle, EM_SETLIMITTEXT, 60, 0);
    SendMessageW(handle, EM_SETCUEBANNER, TRUE, (LPARAM)hint);
    return handle;
}

HWND addButton(int page, int id, const wstring& text, int x, int y, int w, int h, COLORREF color)
{
    HWND handle = addControl(page, L"BUTTON", text, WS_TABSTOP | BS_OWNERDRAW, x, y, w, h, id, fontBold);
    colors[handle] = color;
    return handle;
}

HWND addCombo(int page, int id, const vector<wstring>& items, int x, int y, int w)
{
    HWND handle = addControl(page, L"COMBOBOX", L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, x, y, w, 220, id);
    for (int i = 0; i < (int)items.size(); i++)
    {
        SendMessageW(handle, CB_ADDSTRING, 0, (LPARAM)items[i].c_str());
    }
    SendMessageW(handle, CB_SETCURSEL, 0, 0);
    return handle;
}

HWND addList(int page, int id, const vector<wstring>& titles, const vector<int>& widths, int x, int y, int w, int h)
{
    HWND handle = addControl(page, WC_LISTVIEWW, L"",
                             WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS, x, y, w, h, id,
                             NULL, WS_EX_CLIENTEDGE);
    ListView_SetExtendedListViewStyle(handle, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    for (int i = 0; i < (int)titles.size(); i++)
    {
        LVCOLUMNW column = {};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.pszText = (LPWSTR)titles[i].c_str();
        column.cx = S(widths[i]);
        SendMessageW(handle, LVM_INSERTCOLUMNW, i, (LPARAM)&column);
    }
    return handle;
}

// key is a number that we get back when the user selects the row.
// low = true gives the row a yellow color.
void addRow(int listId, int key, const vector<string>& cells, bool low = false)
{
    HWND list = control(listId);
    int row = ListView_GetItemCount(list);
    for (int i = 0; i < (int)cells.size(); i++)
    {
        wstring text = wide(cells[i]);
        LVITEMW item = {};
        item.iItem = row;
        item.iSubItem = i;
        item.pszText = (LPWSTR)text.c_str();
        if (i == 0)
        {
            item.mask = LVIF_TEXT | LVIF_PARAM;
            item.lParam = low ? -key : key;     // a negative key means low stock
            SendMessageW(list, LVM_INSERTITEMW, 0, (LPARAM)&item);
        }
        else
        {
            SendMessageW(list, LVM_SETITEMTEXTW, row, (LPARAM)&item);
        }
    }
}

int selectedKey(int listId)
{
    HWND list = control(listId);
    int row = ListView_GetNextItem(list, -1, LVNI_SELECTED);
    if (row == -1)
    {
        return 0;
    }
    LVITEMW item = {};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    SendMessageW(list, LVM_GETITEMW, 0, (LPARAM)&item);
    int key = (int)item.lParam;
    return key < 0 ? -key : key;
}

// Selects the row with this key again after the table was filled.
void selectKey(int listId, int key)
{
    HWND list = control(listId);
    int count = ListView_GetItemCount(list);
    for (int i = 0; i < count; i++)
    {
        LVITEMW item = {};
        item.mask = LVIF_PARAM;
        item.iItem = i;
        SendMessageW(list, LVM_GETITEMW, 0, (LPARAM)&item);
        if (key != 0 && (item.lParam == key || item.lParam == -key))
        {
            ListView_SetItemState(list, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            ListView_EnsureVisible(list, i, FALSE);
        }
    }
}

// ---------- Sell page ----------

// Updates the total while the user types.
void updateTotal()
{
    vector<Product> list = store.activeProducts();
    int position = search(list, sellProductId);
    int quantity = 0;
    double discount = 0;
    string total = "-";
    string discountText = getText(ID_SELL_DISCOUNT);
    bool discountOk = discountText == "" || parseNumber(discountText, discount);
    if (position != -1 && parseNumber(getText(ID_SELL_QUANTITY), quantity) && quantity > 0
        && discountOk && discount >= 0 && discount <= MAX_DISCOUNT)
    {
        total = moneyText(calcTotal(list[position].price, quantity, discount));
    }
    setText(ID_SELL_TOTAL, total);
}

void showSellProduct()
{
    vector<Product> list = store.activeProducts();
    int position = search(list, sellProductId);
    if (position == -1)
    {
        sellProductId = 0;
        setText(ID_SELL_PRODUCT, "Select a product");
        setText(ID_SELL_INFO, "");
    }
    else
    {
        setText(ID_SELL_PRODUCT, list[position].name);
        setText(ID_SELL_INFO, "Price: " + moneyText(list[position].price)
                + "\nAvailable: " + to_string(list[position].getQuantity()));
    }
    updateTotal();
}

void refreshSell()
{
    vector<Product> list = store.activeProducts();
    sortProducts(list);
    string text = getText(ID_SELL_SEARCH);
    int id = 0;
    bool isNumber = parseNumber(text, id);

    filling = true;
    ListView_DeleteAllItems(control(ID_SELL_LIST));
    int position = search(list, text);
    for (int i = 0; i < (int)list.size(); i++)
    {
        bool matches = i == position;
        if (matches)
        {
            position = search(list, text, i + 1);
        }
        if (matches || (isNumber && list[i].id == id))
        {
            addRow(ID_SELL_LIST, list[i].id, { to_string(list[i].id), list[i].name, list[i].category,
                   moneyText(list[i].price), to_string(list[i].getQuantity()) }, list[i].isLow());
        }
    }
    selectKey(ID_SELL_LIST, sellProductId);
    filling = false;
    showSellProduct();
}

void sellClicked()
{
    int quantity = 0;
    double discount = 0;
    string discountText = getText(ID_SELL_DISCOUNT);
    if (sellProductId == 0)
    {
        showStatus("Select a product from the table first.", false);
    }
    else if (!parseNumber(getText(ID_SELL_QUANTITY), quantity))
    {
        showStatus("The quantity must be a whole number.", false);
    }
    else if (discountText != "" && !parseNumber(discountText, discount))
    {
        showStatus("The discount must be a number.", false);
    }
    else if (ask("Sell " + to_string(quantity) + " x " + getText(ID_SELL_PRODUCT)
                 + "?\nTotal: " + getText(ID_SELL_TOTAL)))
    {
        Result result = store.sell(sellProductId, quantity, discount);
        if (result.ok)
        {
            setText(ID_SELL_QUANTITY, "");
            setText(ID_SELL_DISCOUNT, "");
        }
        refreshSell();
        showResult(result);
    }
}

// ---------- Returns page ----------

void showReturnInvoice()
{
    vector<Sale> sales = store.validSales();
    int position = -1;
    for (int i = 0; i < (int)sales.size() && position == -1; i++)
    {
        if (sales[i].invoiceNumber == returnInvoice)
        {
            position = i;
        }
    }
    if (position == -1)
    {
        returnInvoice = 0;
        setText(ID_RET_PRODUCT, "Select an invoice");
        setText(ID_RET_INFO, "");
    }
    else
    {
        const Sale& sale = sales[position];
        setText(ID_RET_PRODUCT, "Invoice " + to_string(sale.invoiceNumber));
        setText(ID_RET_INFO, string(sale.productName)
                + "\nUnit price: " + moneyText(sale.unitPrice)
                + "\nDiscount: " + moneyText(sale.discount) + "%"
                + "\nTotal: " + moneyText(sale.total)
                + "\nCan be returned: " + to_string(sale.quantity - sale.returnedQuantity));
    }
}

void refreshReturns()
{
    vector<Sale> sales = store.validSales();
    string text = toLower(getText(ID_RET_SEARCH));

    filling = true;
    ListView_DeleteAllItems(control(ID_RET_LIST));
    for (int i = (int)sales.size() - 1; i >= 0; i--)        // the newest first
    {
        string number = to_string(sales[i].invoiceNumber);
        if (number.find(text) != string::npos || toLower(sales[i].productName).find(text) != string::npos)
        {
            addRow(ID_RET_LIST, sales[i].invoiceNumber, { number, dateText(sales[i].date), sales[i].productName,
                   to_string(sales[i].quantity), to_string(sales[i].returnedQuantity),
                   moneyText(netTotal(sales[i])), sales[i].seller });
        }
    }
    selectKey(ID_RET_LIST, returnInvoice);
    filling = false;
    showReturnInvoice();
}

void returnClicked()
{
    int quantity = 0;
    if (returnInvoice == 0)
    {
        showStatus("Select an invoice from the table first.", false);
    }
    else if (!parseNumber(getText(ID_RET_QUANTITY), quantity))
    {
        showStatus("The quantity must be a whole number.", false);
    }
    else if (ask("Return " + to_string(quantity) + " item(s) from invoice " + to_string(returnInvoice) + "?"))
    {
        Result result = store.returnItems(returnInvoice, quantity);
        if (result.ok)
        {
            setText(ID_RET_QUANTITY, "");
        }
        refreshReturns();
        showResult(result);
    }
}

void openInvoiceClicked()
{
    if (returnInvoice == 0)
    {
        showStatus("Select an invoice from the table first.", false);
        return;
    }
    wstring file = wide(invoiceFileName(returnInvoice));
    if ((INT_PTR)ShellExecuteW(window, L"open", file.c_str(), NULL, NULL, SW_SHOWNORMAL) <= 32)
    {
        showStatus("The invoice file could not be opened.", false);
    }
}

// ---------- Inventory page ----------

void clearProductForm()
{
    editProductId = 0;
    for (int id = ID_INV_ID; id <= ID_INV_MIN; id++)
    {
        setText(id, "");
    }
    SendMessageW(control(ID_INV_ID), EM_SETREADONLY, FALSE, 0);
}

void showEditProduct()
{
    vector<Product> list = store.activeProducts();
    int position = search(list, editProductId);
    if (position == -1)
    {
        clearProductForm();
        return;
    }
    const Product& product = list[position];
    setText(ID_INV_ID, to_string(product.id));
    setText(ID_INV_NAME, product.name);
    setText(ID_INV_CATEGORY, product.category);
    setText(ID_INV_PRICE, moneyText(product.price));
    setText(ID_INV_QUANTITY, to_string(product.getQuantity()));
    setText(ID_INV_MIN, to_string(product.minQuantity));
    SendMessageW(control(ID_INV_ID), EM_SETREADONLY, TRUE, 0);      // the ID never changes
}

// Search modes: 0 = name or category, 1 = ID, 2 = price range, 3 = quantity range
bool matchesSearch(const Product& product, int mode, const string& fromText, const string& toText)
{
    if (mode == 0)
    {
        vector<Product> one(1, product);
        return search(one, fromText) != -1;
    }
    if (mode == 1)
    {
        int id = 0;
        return fromText == "" || (parseNumber(fromText, id) && product.id == id);
    }

    double value = mode == 2 ? product.price : product.getQuantity();
    double from = 0;
    double to = 0;
    bool fromOk = fromText == "" || (parseNumber(fromText, from) && value >= from);
    bool toOk = toText == "" || (parseNumber(toText, to) && value <= to);
    return fromOk && toOk;
}

void refreshInventory()
{
    vector<Product> list = store.activeProducts();
    int sort = (int)SendMessageW(control(ID_INV_SORT), CB_GETCURSEL, 0, 0);
    int mode = (int)SendMessageW(control(ID_INV_MODE), CB_GETCURSEL, 0, 0);
    string from = getText(ID_INV_FROM);
    string to = getText(ID_INV_TO);
    sortProducts(list, (SortField)sort);
    EnableWindow(control(ID_INV_TO), mode >= 2);

    filling = true;
    ListView_DeleteAllItems(control(ID_INV_LIST));
    for (int i = 0; i < (int)list.size(); i++)
    {
        if (matchesSearch(list[i], mode, from, to))
        {
            addRow(ID_INV_LIST, list[i].id, { to_string(list[i].id), list[i].name, list[i].category,
                   moneyText(list[i].price), to_string(list[i].getQuantity()), to_string(list[i].minQuantity),
                   dateText(list[i].dateAdded) }, list[i].isLow());
        }
    }
    selectKey(ID_INV_LIST, editProductId);
    filling = false;
}

void showLowWarning()
{
    int low = (int)store.lowProducts().size();
    if (low > 0)
    {
        showStatus("Warning: " + to_string(low) + " product(s) with low stock (yellow rows).", false);
    }
}

// Reads the form. Returns false and shows a message if something is wrong.
bool readProductForm(Product& product)
{
    string name = getText(ID_INV_NAME);
    string category = getText(ID_INV_CATEGORY);
    int quantity = 0;
    string error;

    if (!parseNumber(getText(ID_INV_ID), product.id) || product.id < 1 || product.id > 99999999)
    {
        error = "The ID must be a whole number from 1 to 99999999.";
    }
    else if (name == "" || (int)name.length() > NAME_SIZE - 1)
    {
        error = "The name must have 1 to " + to_string(NAME_SIZE - 1) + " letters (about half for Arabic).";
    }
    else if (category == "" || (int)category.length() > CATEGORY_SIZE - 1)
    {
        error = "The category must have 1 to " + to_string(CATEGORY_SIZE - 1) + " letters (about half for Arabic).";
    }
    else if (!parseNumber(getText(ID_INV_PRICE), product.price))
    {
        error = "The price must be a number.";
    }
    else if (!parseNumber(getText(ID_INV_QUANTITY), quantity) || !product.setQuantity(quantity))
    {
        error = "The quantity must be a whole number, 0 or more.";
    }
    else if (!parseNumber(getText(ID_INV_MIN), product.minQuantity))
    {
        error = "The low stock limit must be a whole number, 0 or more.";
    }

    if (error != "")
    {
        showStatus(error, false);
        return false;
    }
    copyText(product.name, NAME_SIZE, name);
    copyText(product.category, CATEGORY_SIZE, category);
    return true;
}

void addProductClicked()
{
    Product product;
    if (editProductId != 0)
    {
        showStatus("Press Clear first to add a new product.", false);
    }
    else if (readProductForm(product))
    {
        Result result = store.addProduct(product);
        if (result.ok)
        {
            clearProductForm();
        }
        refreshInventory();
        showResult(result);
    }
}

void saveProductClicked()
{
    Product product;
    if (editProductId == 0)
    {
        showStatus("Select a product from the table first.", false);
    }
    else if (readProductForm(product))
    {
        Result result = store.updateProduct(product);
        refreshInventory();
        showResult(result);
    }
}

void deleteProductClicked()
{
    if (editProductId == 0)
    {
        showStatus("Select a product from the table first.", false);
    }
    else if (ask("Delete " + getText(ID_INV_NAME) + "?"))
    {
        Result result = store.deleteProduct(editProductId);
        if (result.ok)
        {
            clearProductForm();
        }
        refreshInventory();
        showResult(result);
    }
}

// ---------- Reports page ----------

void refreshReports()
{
    vector<Sale> sales = store.validSales();
    vector<Product> low = store.lowProducts();
    int units = 0;
    int best = bestSeller(sales, units);

    setText(ID_REP_SALES, moneyText(totalSales(sales)));
    setText(ID_REP_BEST, best == -1 ? "None yet" : string(sales[best].productName) + " (" + to_string(units) + ")");
    setText(ID_REP_PRODUCTS, to_string(store.activeProducts().size()));
    setText(ID_REP_LOW, to_string(low.size()));

    filling = true;
    ListView_DeleteAllItems(control(ID_REP_LIST));
    for (int i = 0; i < (int)low.size(); i++)
    {
        addRow(ID_REP_LIST, low[i].id, { to_string(low[i].id), low[i].name, low[i].category,
               to_string(low[i].getQuantity()), to_string(low[i].minQuantity) }, true);
    }
    filling = false;
}

// ---------- Users page ----------

void refreshUsers()
{
    vector<User> list = store.activeUsers();
    filling = true;
    selectedUser = "";
    ListView_DeleteAllItems(control(ID_USER_LIST));
    for (int i = 0; i < (int)list.size(); i++)
    {
        addRow(ID_USER_LIST, i + 1, { list[i].name, roleName(list[i].role) });
    }
    filling = false;
}

void addUserClicked()
{
    int choice = (int)SendMessageW(control(ID_USER_ROLE), CB_GETCURSEL, 0, 0);
    Role role = choice == 1 ? Role::Manager : Role::Seller;
    Result result = store.addUser(getText(ID_USER_NAME), getText(ID_USER_PASSWORD), role);
    if (result.ok)
    {
        setText(ID_USER_NAME, "");
        setText(ID_USER_PASSWORD, "");
        refreshUsers();
    }
    showResult(result);
}

void deleteUserClicked()
{
    if (selectedUser == "")
    {
        showStatus("Select a user from the table first.", false);
    }
    else if (ask("Delete " + selectedUser + "?"))
    {
        Result result = store.deleteUser(selectedUser);
        refreshUsers();
        showResult(result);
    }
}

// ---------- Login and password ----------

void loginClicked()
{
    string name = getText(ID_LOGIN_NAME);
    string password = getText(ID_LOGIN_PASSWORD);
    if (!store.hasAdmin())
    {
        Result created = store.createFirstAdmin(name, password);
        if (!created.ok)
        {
            showResult(created);
            return;
        }
    }

    Result result = store.login(name, password);
    setText(ID_LOGIN_PASSWORD, "");
    if (result.ok)
    {
        setText(ID_LOGIN_NAME, "");
        openPage(PAGE_SELL);
    }
    showResult(result);
}

void passwordClicked()
{
    bool correct = store.confirmPassword(getText(ID_PASS_EDIT));
    setText(ID_PASS_EDIT, "");
    if (correct)
    {
        openPage(pageAfterPassword);
        return;
    }
    passwordAttempts--;
    if (passwordAttempts == 0)
    {
        openPage(PAGE_SELL);
        showStatus("Wrong password 3 times. The inventory is closed.", false);
    }
    else
    {
        showStatus("Wrong password. Attempts left: " + to_string(passwordAttempts), false);
    }
}

void logoutClicked()
{
    store.logout();
    sellProductId = 0;
    returnInvoice = 0;
    clearProductForm();
    int edits[] = { ID_SELL_SEARCH, ID_SELL_QUANTITY, ID_SELL_DISCOUNT, ID_RET_SEARCH, ID_RET_QUANTITY,
                    ID_INV_FROM, ID_INV_TO, ID_USER_NAME, ID_USER_PASSWORD, ID_PASS_EDIT };
    for (int id : edits)
    {
        setText(id, "");
    }
    openPage(PAGE_LOGIN);
}

// ---------- Pages ----------

bool needsPassword(Page page)
{
    return page == PAGE_INVENTORY || page == PAGE_REPORTS;
}

void navClicked(Page page)
{
    if (needsPassword(page) && !needsPassword(currentPage))
    {
        pageAfterPassword = page;       // ask for the password first
        passwordAttempts = 3;
        openPage(PAGE_PASSWORD);
    }
    else
    {
        openPage(page);
    }
}

void openPage(Page page)
{
    currentPage = page;
    showStatus("");
    int firstEdit = 0;
    switch (page)
    {
    case PAGE_LOGIN:
        setText(ID_LOGIN_BUTTON, store.hasAdmin() ? "Login" : "Create Admin account");
        firstEdit = ID_LOGIN_NAME;
        break;
    case PAGE_SELL:
        refreshSell();
        firstEdit = ID_SELL_SEARCH;
        break;
    case PAGE_RETURNS:
        refreshReturns();
        firstEdit = ID_RET_SEARCH;
        break;
    case PAGE_INVENTORY:
        clearProductForm();
        refreshInventory();
        showLowWarning();
        firstEdit = ID_INV_FROM;
        break;
    case PAGE_REPORTS:
        refreshReports();
        firstEdit = ID_REP_EXPORT;
        break;
    case PAGE_USERS:
        refreshUsers();
        firstEdit = ID_USER_NAME;
        break;
    default:
        firstEdit = ID_PASS_EDIT;
        break;
    }

    for (int i = 0; i < PAGE_COUNT; i++)
    {
        for (HWND handle : pageControls[i])
        {
            ShowWindow(handle, i == page ? SW_SHOW : SW_HIDE);
        }
    }
    bool seller = store.user().role == Role::Seller;
    for (HWND handle : navButtons)
    {
        int id = GetDlgCtrlID(handle);
        bool allowed = id == ID_LOGOUT || id == ID_NAV_FIRST + PAGE_SELL || id == ID_NAV_FIRST + PAGE_RETURNS || !seller;
        ShowWindow(handle, page != PAGE_LOGIN && allowed ? SW_SHOW : SW_HIDE);
    }
    InvalidateRect(window, NULL, TRUE);
    SetFocus(control(firstEdit));
}

void addField(int page, const wstring& label, int id, int y, DWORD style = 0)
{
    addLabel(page, label, 816, y - 2, 224, 19, 0, COLOR_MUTED);
    addEdit(page, id, 816, y + 19, 224, L"", style);
}

void createControls()
{
    // Side menu
    const wchar_t* names[] = { L"", L"Sell", L"Returns", L"Inventory", L"Reports", L"Users" };
    for (int page = PAGE_SELL; page <= PAGE_USERS; page++)
    {
        navButtons.push_back(addButton(-1, ID_NAV_FIRST + page, names[page], 0, 90 + (page - 1) * 46, SIDE, 46, COLOR_SIDE));
    }
    navButtons.push_back(addButton(-1, ID_LOGOUT, L"Logout", 0, HEIGHT - 56, SIDE, 46, COLOR_SIDE));
    HWND status = addLabel(-1, L"", 224, 596, 832, 34, ID_STATUS, COLOR_GREEN, fontBold);
    ShowWindow(status, SW_SHOW);

    // Login
    addLabel(PAGE_LOGIN, L"Warehouse", 390, 150, 300, 40, 0, COLOR_DARK, fontTitle);
    addLabel(PAGE_LOGIN, L"Inventory and sales system", 390, 190, 300, 22, 0, COLOR_MUTED);
    addLabel(PAGE_LOGIN, L"User name", 390, 236, 300, 18, 0, COLOR_MUTED);
    addEdit(PAGE_LOGIN, ID_LOGIN_NAME, 390, 256, 300);
    addLabel(PAGE_LOGIN, L"Password", 390, 298, 300, 18, 0, COLOR_MUTED);
    addEdit(PAGE_LOGIN, ID_LOGIN_PASSWORD, 390, 318, 300, L"", ES_PASSWORD);
    addButton(PAGE_LOGIN, ID_LOGIN_BUTTON, L"Login", 390, 370, 300, 40, COLOR_BLUE);

    // Password before the inventory
    addLabel(PAGE_PASSWORD, L"Enter your password again to open this page.", 244, 104, 420, 22);
    addEdit(PAGE_PASSWORD, ID_PASS_EDIT, 244, 136, 260, L"", ES_PASSWORD);
    addButton(PAGE_PASSWORD, ID_PASS_BUTTON, L"Continue", 516, 133, 120, 33, COLOR_BLUE);

    // Sell
    addEdit(PAGE_SELL, ID_SELL_SEARCH, 236, 92, 536, L"Search by name, category or ID");
    addList(PAGE_SELL, ID_SELL_LIST, { L"ID", L"Name", L"Category", L"Price", L"Available" },
            { 60, 180, 120, 75, 75 }, 236, 128, 536, 440);
    addLabel(PAGE_SELL, L"Select a product", 816, 94, 224, 44, ID_SELL_PRODUCT, COLOR_DARK, fontBold);
    addLabel(PAGE_SELL, L"", 816, 140, 224, 44, ID_SELL_INFO, COLOR_MUTED);
    addField(PAGE_SELL, L"Quantity", ID_SELL_QUANTITY, 194);
    addField(PAGE_SELL, L"Discount % (0 to 20)", ID_SELL_DISCOUNT, 250);
    addLabel(PAGE_SELL, L"Total", 816, 312, 224, 18, 0, COLOR_MUTED);
    addLabel(PAGE_SELL, L"-", 816, 330, 224, 40, ID_SELL_TOTAL, COLOR_DARK, fontBig);
    addButton(PAGE_SELL, ID_SELL_BUTTON, L"Sell", 816, 386, 224, 40, COLOR_GREEN);

    // Returns
    addEdit(PAGE_RETURNS, ID_RET_SEARCH, 236, 92, 536, L"Search by invoice number or product");
    addList(PAGE_RETURNS, ID_RET_LIST, { L"Invoice", L"Date", L"Product", L"Sold", L"Returned", L"Net total", L"Seller" },
            { 56, 92, 106, 42, 68, 76, 68 }, 236, 128, 536, 440);
    addLabel(PAGE_RETURNS, L"Select an invoice", 816, 94, 224, 22, ID_RET_PRODUCT, COLOR_DARK, fontBold);
    addLabel(PAGE_RETURNS, L"", 816, 122, 224, 110, ID_RET_INFO, COLOR_MUTED);
    addField(PAGE_RETURNS, L"Quantity to return", ID_RET_QUANTITY, 244);
    addButton(PAGE_RETURNS, ID_RET_BUTTON, L"Return items", 816, 306, 224, 40, COLOR_BLUE);
    addButton(PAGE_RETURNS, ID_RET_OPEN, L"Open invoice file", 816, 356, 224, 36, COLOR_GRAY);

    // Inventory
    addCombo(PAGE_INVENTORY, ID_INV_MODE, { L"Name or category", L"ID", L"Price range", L"Quantity range" }, 236, 92, 140);
    addEdit(PAGE_INVENTORY, ID_INV_FROM, 384, 92, 110, L"Search / from");
    addEdit(PAGE_INVENTORY, ID_INV_TO, 502, 92, 80, L"To");
    addCombo(PAGE_INVENTORY, ID_INV_SORT, { L"Sort: category, price", L"Sort: name", L"Sort: ID", L"Sort: price", L"Sort: quantity" },
             590, 92, 182);
    addList(PAGE_INVENTORY, ID_INV_LIST, { L"ID", L"Name", L"Category", L"Price", L"Qty", L"Min", L"Added" },
            { 46, 118, 86, 72, 48, 44, 92 }, 236, 128, 536, 440);
    addField(PAGE_INVENTORY, L"ID", ID_INV_ID, 90);
    addField(PAGE_INVENTORY, L"Name", ID_INV_NAME, 142);
    addField(PAGE_INVENTORY, L"Category", ID_INV_CATEGORY, 194);
    addField(PAGE_INVENTORY, L"Price", ID_INV_PRICE, 246);
    addField(PAGE_INVENTORY, L"Quantity", ID_INV_QUANTITY, 298);
    addField(PAGE_INVENTORY, L"Low stock limit", ID_INV_MIN, 350);
    addButton(PAGE_INVENTORY, ID_INV_ADD, L"Add new", 816, 412, 224, 34, COLOR_GREEN);
    addButton(PAGE_INVENTORY, ID_INV_SAVE, L"Save changes", 816, 452, 224, 34, COLOR_BLUE);
    addButton(PAGE_INVENTORY, ID_INV_DELETE, L"Delete", 816, 492, 108, 34, COLOR_RED);
    addButton(PAGE_INVENTORY, ID_INV_CLEAR, L"Clear", 932, 492, 108, 34, COLOR_GRAY);

    // Reports
    const wchar_t* captions[] = { L"Total sales after returns", L"Best-selling product", L"Products", L"Low stock" };
    for (int i = 0; i < 4; i++)
    {
        addLabel(PAGE_REPORTS, captions[i], 236 + i * 212, 92, 172, 18, 0, COLOR_MUTED);
        addLabel(PAGE_REPORTS, L"", 236 + i * 212, 116, 172, 46, ID_REP_SALES + i, COLOR_DARK, i == 1 ? fontBold : fontBig);
    }
    addLabel(PAGE_REPORTS, L"Low stock products", 236, 206, 300, 22, 0, COLOR_DARK, fontBold);
    addButton(PAGE_REPORTS, ID_REP_EXPORT, L"Export report.csv", 864, 200, 180, 34, COLOR_BLUE);
    addList(PAGE_REPORTS, ID_REP_LIST, { L"ID", L"Name", L"Category", L"Quantity", L"Minimum" },
            { 90, 280, 200, 105, 105 }, 236, 244, 808, 324);

    // Users
    addList(PAGE_USERS, ID_USER_LIST, { L"Name", L"Role" }, { 300, 200 }, 236, 92, 536, 476);
    addField(PAGE_USERS, L"User name", ID_USER_NAME, 90);
    addField(PAGE_USERS, L"Password", ID_USER_PASSWORD, 142, ES_PASSWORD);
    addLabel(PAGE_USERS, L"Role", 816, 194, 224, 18, 0, COLOR_MUTED);
    addCombo(PAGE_USERS, ID_USER_ROLE, { L"Seller", L"Manager" }, 816, 213, 224);
    addButton(PAGE_USERS, ID_USER_ADD, L"Add user", 816, 262, 224, 36, COLOR_GREEN);
    addButton(PAGE_USERS, ID_USER_DELETE, L"Delete selected user", 816, 306, 224, 36, COLOR_RED);
}

// ---------- Drawing ----------

void drawCard(HDC dc, int x, int y, int w, int h)
{
    HPEN pen = CreatePen(PS_SOLID, 1, COLOR_LINE);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, brushCard);
    RoundRect(dc, S(x), S(y), S(x + w), S(y + h), S(10), S(10));
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void drawText(HDC dc, const wstring& text, int x, int y, int w, int h, HFONT font, COLORREF color)
{
    RECT area = { S(x), S(y), S(x + w), S(y + h) };
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, text.c_str(), -1, &area, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, oldFont);
}

void paintWindow()
{
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);
    FillRect(dc, &paint.rcPaint, brushBack);

    if (currentPage == PAGE_LOGIN)
    {
        drawCard(dc, 360, 126, 360, 320);
    }
    else
    {
        RECT side = { 0, 0, S(SIDE), S(HEIGHT) };
        HBRUSH brush = CreateSolidBrush(COLOR_SIDE);
        FillRect(dc, &side, brush);
        DeleteObject(brush);
        drawText(dc, L"Warehouse", 24, 20, 160, 34, fontTitle, RGB(255, 255, 255));
        drawText(dc, wide(string(store.user().name) + " (" + roleName(store.user().role) + ")"),
                 24, 54, 164, 20, fontNormal, RGB(170, 182, 200));

        const wchar_t* titles[] = { L"", L"Sell", L"Returns", L"Inventory", L"Reports", L"Users", L"Password" };
        drawText(dc, titles[currentPage], 224, 24, 500, 40, fontTitle, COLOR_DARK);

        if (currentPage == PAGE_REPORTS)
        {
            for (int i = 0; i < 4; i++)
            {
                drawCard(dc, 224 + i * 212, 80, 196, 96);
            }
            drawCard(dc, 224, 190, 832, 392);
        }
        else if (currentPage == PAGE_PASSWORD)
        {
            drawCard(dc, 224, 80, 832, 110);
        }
        else
        {
            drawCard(dc, 224, 80, 560, 502);
            drawCard(dc, 800, 80, 256, 502);
        }
    }
    EndPaint(window, &paint);
}

COLORREF darker(COLORREF color)
{
    return RGB(GetRValue(color) * 8 / 10, GetGValue(color) * 8 / 10, GetBValue(color) * 8 / 10);
}

void drawButton(const DRAWITEMSTRUCT& item)
{
    bool nav = item.CtlID > ID_NAV_FIRST && item.CtlID <= ID_LOGOUT;
    bool active = item.CtlID == (UINT)(ID_NAV_FIRST + currentPage)
               || (currentPage == PAGE_PASSWORD && item.CtlID == (UINT)(ID_NAV_FIRST + pageAfterPassword));
    COLORREF color = colors[item.hwndItem];
    if (nav && active)
    {
        color = COLOR_SIDE_ACTIVE;
    }
    if (item.itemState & ODS_SELECTED)
    {
        color = darker(color);
    }

    RECT area = item.rcItem;
    HBRUSH brush = CreateSolidBrush(color);
    if (nav)
    {
        FillRect(item.hDC, &area, brush);
    }
    else
    {
        FillRect(item.hDC, &area, brushCard);
        HGDIOBJ oldBrush = SelectObject(item.hDC, brush);
        HGDIOBJ oldPen = SelectObject(item.hDC, GetStockObject(NULL_PEN));
        RoundRect(item.hDC, area.left, area.top, area.right + 1, area.bottom + 1, S(8), S(8));
        SelectObject(item.hDC, oldPen);
        SelectObject(item.hDC, oldBrush);
    }
    DeleteObject(brush);

    wchar_t text[64];
    GetWindowTextW(item.hwndItem, text, 64);
    HGDIOBJ oldFont = SelectObject(item.hDC, fontBold);
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, RGB(255, 255, 255));
    RECT textArea = area;
    if (nav)
    {
        textArea.left += S(24);
    }
    DrawTextW(item.hDC, text, -1, &textArea, DT_SINGLELINE | DT_VCENTER | (nav ? DT_LEFT : DT_CENTER));
    SelectObject(item.hDC, oldFont);

    if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT))
    {
        InflateRect(&area, -S(4), -S(4));
        DrawFocusRect(item.hDC, &area);
    }
}

// ---------- Events ----------

void buttonClicked(int id)
{
    if (id > ID_NAV_FIRST && id < ID_LOGOUT)
    {
        navClicked((Page)(id - ID_NAV_FIRST));
        return;
    }
    switch (id)
    {
    case ID_LOGOUT:       logoutClicked();        break;
    case ID_LOGIN_BUTTON: loginClicked();         break;
    case ID_PASS_BUTTON:  passwordClicked();      break;
    case ID_SELL_BUTTON:  sellClicked();          break;
    case ID_RET_BUTTON:   returnClicked();        break;
    case ID_RET_OPEN:     openInvoiceClicked();   break;
    case ID_INV_ADD:      addProductClicked();    break;
    case ID_INV_SAVE:     saveProductClicked();   break;
    case ID_INV_DELETE:   deleteProductClicked(); break;
    case ID_INV_CLEAR:    clearProductForm(); refreshInventory(); showStatus(""); break;
    case ID_REP_EXPORT:   showResult(store.exportReport()); break;
    case ID_USER_ADD:     addUserClicked();       break;
    case ID_USER_DELETE:  deleteUserClicked();    break;
    }
}

// Enter presses the focused button, or the main button of the page.
void enterPressed()
{
    int id = GetDlgCtrlID(GetFocus());
    wchar_t type[32] = L"";
    GetClassNameW(GetFocus(), type, 32);
    if (lstrcmpiW(type, L"Button") == 0)
    {
        buttonClicked(id);
    }
    else if (currentPage == PAGE_LOGIN)
    {
        buttonClicked(ID_LOGIN_BUTTON);
    }
    else if (currentPage == PAGE_PASSWORD)
    {
        buttonClicked(ID_PASS_BUTTON);
    }
    else if (id == ID_SELL_QUANTITY || id == ID_SELL_DISCOUNT)
    {
        buttonClicked(ID_SELL_BUTTON);
    }
    else if (id == ID_RET_QUANTITY)
    {
        buttonClicked(ID_RET_BUTTON);
    }
}

void commandReceived(int id, int event)
{
    if (id == IDOK)
    {
        enterPressed();
    }
    else if (event == BN_CLICKED && id >= ID_NAV_FIRST)
    {
        buttonClicked(id);
    }
    else if (event == EN_CHANGE && !filling)
    {
        switch (id)
        {
        case ID_SELL_SEARCH:   refreshSell();      break;
        case ID_SELL_QUANTITY:
        case ID_SELL_DISCOUNT: updateTotal();      break;
        case ID_RET_SEARCH:    refreshReturns();   break;
        case ID_INV_FROM:
        case ID_INV_TO:        refreshInventory(); break;
        }
    }
    else if (event == CBN_SELCHANGE && (id == ID_INV_MODE || id == ID_INV_SORT))
    {
        refreshInventory();
    }
}

void rowSelected(int listId)
{
    int key = selectedKey(listId);
    switch (listId)
    {
    case ID_SELL_LIST:
        sellProductId = key;
        showSellProduct();
        break;
    case ID_RET_LIST:
        returnInvoice = key;
        showReturnInvoice();
        break;
    case ID_INV_LIST:
        editProductId = key;
        showEditProduct();
        break;
    case ID_USER_LIST:
    {
        vector<User> list = store.activeUsers();
        selectedUser = key >= 1 && key <= (int)list.size() ? list[key - 1].name : "";
        break;
    }
    }
}

LRESULT notifyReceived(LPARAM lParam)
{
    NMHDR* header = (NMHDR*)lParam;
    if (header->code == LVN_ITEMCHANGED && !filling)
    {
        NMLISTVIEW* change = (NMLISTVIEW*)lParam;
        if ((change->uNewState & LVIS_SELECTED) && !(change->uOldState & LVIS_SELECTED))
        {
            rowSelected((int)header->idFrom);
        }
    }
    else if (header->code == NM_CUSTOMDRAW && header->idFrom >= ID_SELL_SEARCH)
    {
        NMLVCUSTOMDRAW* draw = (NMLVCUSTOMDRAW*)lParam;
        if (draw->nmcd.dwDrawStage == CDDS_PREPAINT)
        {
            return CDRF_NOTIFYITEMDRAW;
        }
        if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT && (int)draw->nmcd.lItemlParam < 0)
        {
            draw->clrTextBk = COLOR_LOW;        // low stock
        }
    }
    return CDRF_DODEFAULT;
}

LRESULT CALLBACK windowProc(HWND handle, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        commandReceived(LOWORD(wParam), HIWORD(wParam));
        return 0;
    case WM_NOTIFY:
        return notifyReceived(lParam);
    case WM_DRAWITEM:
        drawButton(*(DRAWITEMSTRUCT*)lParam);
        return TRUE;
    case WM_CTLCOLORSTATIC:
    {
        HWND label = (HWND)lParam;
        bool status = label == control(ID_STATUS);
        SetTextColor((HDC)wParam, colors.count(label) ? colors[label] : COLOR_DARK);
        SetBkColor((HDC)wParam, status ? COLOR_BACK : COLOR_CARD);
        return (LRESULT)(status ? brushBack : brushCard);
    }
    case WM_ERASEBKGND:
        return 1;               // paintWindow draws everything
    case WM_PAINT:
        paintWindow();
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(handle, message, wParam, lParam);
}

// ---------- Start ----------

HFONT makeFont(int size, int weight)
{
    return CreateFontW(-S(size), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
}

// The data files are always beside the program.
void useProgramFolder()
{
    wchar_t path[1024];
    DWORD length = GetModuleFileNameW(NULL, path, 1024);
    wstring folder(path, length);
    SetCurrentDirectoryW(folder.substr(0, folder.find_last_of(L'\\')).c_str());
}

// Follows the zoom of Windows, but never bigger than the screen.
void chooseScale()
{
    HDC dc = GetDC(NULL);
    scale = GetDeviceCaps(dc, LOGPIXELSX) / 96.0;
    ReleaseDC(NULL, dc);
    RECT area;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    double widest = (area.right - area.left) / (WIDTH + 20.0);
    double highest = (area.bottom - area.top) / (HEIGHT + 45.0);
    if (scale > widest)
    {
        scale = widest;
    }
    if (scale > highest)
    {
        scale = highest;
    }
}

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ LPWSTR, _In_ int show)
{
    SetProcessDPIAware();
    useProgramFolder();

    // Two open copies could write on each other's data, so only one can open.
    HANDLE single = CreateMutexW(NULL, TRUE, L"WarehouseUI_single_instance");
    if (single == NULL || GetLastError() == ERROR_ALREADY_EXISTS)
    {
        MessageBoxW(NULL, L"Warehouse is already open.", L"Warehouse", MB_OK | MB_ICONINFORMATION);
        return 0;
    }

    INITCOMMONCONTROLSEX controls = { sizeof(controls), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&controls);
    chooseScale();
    fontNormal = makeFont(14, FW_NORMAL);
    fontBold = makeFont(15, FW_SEMIBOLD);
    fontTitle = makeFont(24, FW_SEMIBOLD);
    fontBig = makeFont(26, FW_SEMIBOLD);
    brushBack = CreateSolidBrush(COLOR_BACK);
    brushCard = CreateSolidBrush(COLOR_CARD);

    WNDCLASSW type = {};
    type.lpfnWndProc = windowProc;
    type.hInstance = instance;
    type.hCursor = LoadCursorW(NULL, IDC_ARROW);
    type.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    type.lpszClassName = L"WarehouseUI";
    RegisterClassW(&type);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT area = { 0, 0, S(WIDTH), S(HEIGHT) };
    AdjustWindowRect(&area, style, FALSE);
    window = CreateWindowExW(0, L"WarehouseUI", L"Warehouse", style, CW_USEDEFAULT, CW_USEDEFAULT,
                             area.right - area.left, area.bottom - area.top, NULL, NULL, instance, NULL);
    if (window == NULL)
    {
        return 1;
    }

    createControls();
    string warnings = store.startupWarnings();
    openPage(PAGE_LOGIN);
    if (warnings != "")
    {
        showStatus(warnings, false);
    }
    else if (!store.hasAdmin())
    {
        showStatus("There is no Admin yet. Choose a name and a password for the Admin account.");
    }
    ShowWindow(window, show);
    UpdateWindow(window);

    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0)
    {
        if (!IsDialogMessageW(window, &message))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return 0;
}
