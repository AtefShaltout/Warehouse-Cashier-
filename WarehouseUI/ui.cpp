// ui.cpp : the windows, buttons and tables. The logic is in store.cpp.
// It uses only the Windows API (windows.h), which comes with Visual Studio.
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

enum Page { PAGE_LOGIN, PAGE_SELL, PAGE_RETURNS, PAGE_INVENTORY, PAGE_REPORTS, PAGE_USERS, PAGE_PASSWORD, PAGE_COUNT };
const wchar_t* PAGE_NAMES[] = { L"Login", L"Sell", L"Returns", L"Inventory", L"Reports", L"Users", L"Password" };

enum ControlId
{
    ID_NAV = 100, ID_LOGOUT = 120, ID_STATUS,           // a menu button is ID_NAV + page
    ID_LOGIN_NAME = 200, ID_LOGIN_PASSWORD, ID_LOGIN_BUTTON, ID_PASS_EDIT, ID_PASS_BUTTON,
    ID_SELL_SEARCH = 300, ID_SELL_LIST, ID_SELL_PRODUCT, ID_SELL_INFO, ID_SELL_QUANTITY,
    ID_SELL_DISCOUNT, ID_SELL_TOTAL, ID_SELL_BUTTON,
    ID_RET_SEARCH = 400, ID_RET_LIST, ID_RET_PRODUCT, ID_RET_INFO, ID_RET_QUANTITY, ID_RET_BUTTON, ID_RET_OPEN,
    ID_INV_MODE = 500, ID_INV_FROM, ID_INV_TO, ID_INV_SORT, ID_INV_LIST,
    ID_INV_ID, ID_INV_NAME, ID_INV_CATEGORY, ID_INV_PRICE, ID_INV_QUANTITY, ID_INV_MIN,
    ID_INV_ADD, ID_INV_SAVE, ID_INV_DELETE, ID_INV_CLEAR,
    ID_REP_SALES = 600, ID_REP_BEST, ID_REP_PRODUCTS, ID_REP_LOW, ID_REP_LIST, ID_REP_EXPORT,
    ID_USER_LIST = 700, ID_USER_NAME, ID_USER_PASSWORD, ID_USER_ROLE, ID_USER_ADD, ID_USER_DELETE
};

const COLORREF BACK = RGB(243, 245, 249), WHITE = RGB(255, 255, 255), LINE = RGB(221, 226, 235);
const COLORREF SIDE_BACK = RGB(30, 41, 59), SIDE_ACTIVE = RGB(51, 65, 92), SIDE_TEXT = RGB(170, 182, 200);
const COLORREF DARK = RGB(31, 41, 55), MUTED = RGB(100, 110, 125), GRAY = RGB(100, 116, 139);
const COLORREF BLUE = RGB(37, 99, 235), RED = RGB(200, 38, 38), GREEN = RGB(21, 128, 61), YELLOW = RGB(255, 240, 200);
const int WIDTH = 1080, HEIGHT = 640, SIDE = 200;

Store store;
HWND window;
double scale = 1;                   // for screens with 125%, 150%...
Page currentPage = PAGE_LOGIN, pageAfterPassword = PAGE_INVENTORY;
int passwordAttempts = 3;
bool filling = false;               // true while the code (not the user) fills a table
map<int, int> selected;             // table ID -> key of the selected row, 0 = nothing
map<HWND, COLORREF> colors;         // text color of labels, back color of buttons
vector<HWND> pageControls[PAGE_COUNT];
HFONT fontNormal, fontBold, fontTitle, fontBig;
HBRUSH brushBack, brushWhite;

// ---------- Text helpers ----------

int S(int value) { return (int)(value * scale + 0.5); }
HWND control(int id) { return GetDlgItem(window, id); }

wstring wide(const string& text)            // UTF-8 -> Windows text
{
    wstring result(text.length() + 1, L'\0');
    int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, &result[0], (int)result.length());
    result.resize(length > 0 ? length - 1 : 0);
    return result;
}

string getText(int id)                      // Windows text -> UTF-8, without spaces at the ends
{
    wchar_t text[200] = L"";
    char bytes[800] = "";
    GetWindowTextW(control(id), text, 200);
    WideCharToMultiByte(CP_UTF8, 0, text, -1, bytes, 800, NULL, NULL);
    string result = bytes;
    result.erase(0, result.find_first_not_of(" \t"));
    result.erase(result.find_last_not_of(" \t") + 1);
    return result;
}

void setText(int id, const string& text) { SetWindowTextW(control(id), wide(text).c_str()); }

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
    colors[control(ID_STATUS)] = ok ? GREEN : RED;
    setText(ID_STATUS, text);
    InvalidateRect(control(ID_STATUS), NULL, TRUE);
}

template <class T>
bool readNumber(int id, const string& label, T& value)
{
    bool ok = parseNumber(getText(id), value);
    if (!ok)
        showStatus(label + " must be a number.", false);
    return ok;
}

bool readName(int id, const string& label, char destination[], int size)
{
    string text = getText(id);
    bool ok = text != "" && (int)text.length() < size;
    if (ok)
        copyText(destination, size, text);
    else
        showStatus(label + " must have 1 to " + to_string(size - 1) + " letters (about half for Arabic).", false);
    return ok;
}

bool ask(const string& question)
{
    return MessageBoxW(window, wide(question).c_str(), L"Warehouse", MB_YESNO | MB_ICONQUESTION) == IDYES;
}

// ---------- Creating controls ----------

HWND add(int page, const wchar_t* type, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id,
         HFONT font = NULL, DWORD border = 0)
{
    HWND handle = CreateWindowExW(border, type, text, WS_CHILD | style, S(x), S(y), S(w), S(h),
                                  window, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageW(handle, WM_SETFONT, (WPARAM)(font ? font : fontNormal), TRUE);
    pageControls[page].push_back(handle);
    return handle;
}

HWND addLabel(int page, const wchar_t* text, int x, int y, int w, int h, int id = 0, COLORREF color = MUTED, HFONT font = NULL)
{
    HWND handle = add(page, L"STATIC", text, SS_NOPREFIX, x, y, w, h, id, font);
    colors[handle] = color;
    return handle;
}

void addEdit(int page, int id, int x, int y, int w, const wchar_t* hint = L"", DWORD style = 0)
{
    HWND handle = add(page, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL | style, x, y, w, 28, id, NULL, WS_EX_CLIENTEDGE);
    SendMessageW(handle, EM_SETLIMITTEXT, 60, 0);
    SendMessageW(handle, EM_SETCUEBANNER, TRUE, (LPARAM)hint);
}

// A label with an edit under it, in the right card.
void addField(int page, const wchar_t* label, int id, int y, DWORD style = 0)
{
    addLabel(page, label, 816, y - 2, 224, 19);
    addEdit(page, id, 816, y + 19, 224, L"", style);
}

void addButton(int page, int id, const wchar_t* text, int x, int y, int w, int h, COLORREF color)
{
    colors[add(page, L"BUTTON", text, WS_TABSTOP | BS_OWNERDRAW, x, y, w, h, id, fontBold)] = color;
}

void addCombo(int page, int id, const vector<const wchar_t*>& items, int x, int y, int w)
{
    HWND handle = add(page, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST, x, y, w, 220, id);
    for (const wchar_t* item : items)
        SendMessageW(handle, CB_ADDSTRING, 0, (LPARAM)item);
    SendMessageW(handle, CB_SETCURSEL, 0, 0);
}

int comboChoice(int id) { return (int)SendMessageW(control(id), CB_GETCURSEL, 0, 0); }

struct Column { const wchar_t* title; int width; };

void addList(int page, int id, const vector<Column>& columns, int y, int w, int h)
{
    HWND handle = add(page, WC_LISTVIEWW, L"", WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                      236, y, w, h, id, NULL, WS_EX_CLIENTEDGE);
    ListView_SetExtendedListViewStyle(handle, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    for (int i = 0; i < (int)columns.size(); i++)
    {
        LVCOLUMNW column = {};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.pszText = (LPWSTR)columns[i].title;
        column.cx = S(columns[i].width);
        SendMessageW(handle, LVM_INSERTCOLUMNW, i, (LPARAM)&column);
    }
}

struct Row
{
    int key;                        // we get it back when the user selects the row
    bool low;                       // low stock rows are yellow
    vector<string> cells;
};

void fillList(int listId, const vector<Row>& rows)
{
    HWND list = control(listId);
    filling = true;
    ListView_DeleteAllItems(list);
    for (int r = 0; r < (int)rows.size(); r++)
    {
        LVITEMW item = {};
        item.mask = LVIF_PARAM | LVIF_STATE;
        item.iItem = r;
        item.lParam = rows[r].low ? -rows[r].key : rows[r].key;     // a negative key means low stock
        item.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
        item.state = rows[r].key == selected[listId] ? item.stateMask : 0;
        SendMessageW(list, LVM_INSERTITEMW, 0, (LPARAM)&item);
        for (int c = 0; c < (int)rows[r].cells.size(); c++)
        {
            wstring text = wide(rows[r].cells[c]);
            LVITEMW cell = {};
            cell.iSubItem = c;
            cell.pszText = &text[0];
            SendMessageW(list, LVM_SETITEMTEXTW, r, (LPARAM)&cell);
        }
    }
    filling = false;
}

// ---------- Filling the pages ----------

// Modes: 0 = name or category, 1 = ID, 2 = price range, 3 = quantity range
bool matches(const Product& product, int mode, const string& fromText, const string& toText = "")
{
    if (mode == 0)
        return search(vector<Product>(1, product), fromText) != -1;
    int id = 0;
    if (mode == 1)
        return fromText == "" || (parseNumber(fromText, id) && product.id == id);
    double value = mode == 2 ? product.price : product.getQuantity();
    double from = 0, to = 0;
    return (fromText == "" || (parseNumber(fromText, from) && value >= from))
        && (toText == "" || (parseNumber(toText, to) && value <= to));
}

// Shows the selected product and the total, also while the user types.
void showSellProduct()
{
    vector<Product> list = store.activeProducts();
    int position = search(list, selected[ID_SELL_LIST]);
    int quantity = 0;
    double discount = 0;
    string discountText = getText(ID_SELL_DISCOUNT), name = "Select a product", info, total = "-";
    if (position != -1)
    {
        const Product& p = list[position];
        name = p.name;
        info = "Price: " + moneyText(p.price) + "\nAvailable: " + to_string(p.getQuantity());
        if (parseNumber(getText(ID_SELL_QUANTITY), quantity) && quantity > 0
            && (discountText == "" || parseNumber(discountText, discount)) && discount >= 0 && discount <= MAX_DISCOUNT)
            total = moneyText(calcTotal(p.price, quantity, discount));
    }
    setText(ID_SELL_PRODUCT, name);
    setText(ID_SELL_INFO, info);
    setText(ID_SELL_TOTAL, total);
}

void showReturnInvoice()
{
    string title = "Select an invoice", info;
    for (const Sale& s : store.validSales())
        if (s.invoiceNumber == selected[ID_RET_LIST])
        {
            title = "Invoice " + to_string(s.invoiceNumber);
            info = string(s.productName) + "\nUnit price: " + moneyText(s.unitPrice)
                 + "\nDiscount: " + moneyText(s.discount) + "%\nTotal: " + moneyText(s.total)
                 + "\nCan be returned: " + to_string(s.quantity - s.returnedQuantity);
        }
    setText(ID_RET_PRODUCT, title);
    setText(ID_RET_INFO, info);
}

// Shows the selected product in the form, or an empty form.
void showEditProduct()
{
    vector<Product> list = store.activeProducts();
    int position = search(list, selected[ID_INV_LIST]);
    vector<string> values(6);
    if (position != -1)
    {
        const Product& p = list[position];
        values = { to_string(p.id), p.name, p.category, moneyText(p.price),
                   to_string(p.getQuantity()), to_string(p.minQuantity) };
    }
    for (int i = 0; i < 6; i++)
        setText(ID_INV_ID + i, values[i]);
    SendMessageW(control(ID_INV_ID), EM_SETREADONLY, position != -1, 0);        // the ID never changes
}

void refreshPage()
{
    vector<Row> rows;
    vector<Product> products = store.activeProducts();
    vector<Sale> sales = store.validSales();
    switch (currentPage)
    {
    case PAGE_SELL:
    {
        string text = getText(ID_SELL_SEARCH);
        sortProducts(products);
        for (const Product& p : products)
            if (matches(p, 0, text) || matches(p, 1, text))
                rows.push_back({ p.id, p.isLow(), { to_string(p.id), p.name, p.category, moneyText(p.price),
                                                    to_string(p.getQuantity()) } });
        fillList(ID_SELL_LIST, rows);
        showSellProduct();
        break;
    }
    case PAGE_RETURNS:
    {
        string text = toLower(getText(ID_RET_SEARCH));
        for (int i = (int)sales.size() - 1; i >= 0; i--)        // the newest first
        {
            const Sale& s = sales[i];
            string number = to_string(s.invoiceNumber);
            if (number.find(text) != string::npos || toLower(s.productName).find(text) != string::npos)
                rows.push_back({ s.invoiceNumber, false, { number, dateText(s.date), s.productName, to_string(s.quantity),
                                 to_string(s.returnedQuantity), moneyText(netTotal(s)), s.seller } });
        }
        fillList(ID_RET_LIST, rows);
        showReturnInvoice();
        break;
    }
    case PAGE_INVENTORY:
        sortProducts(products, (SortField)comboChoice(ID_INV_SORT));
        EnableWindow(control(ID_INV_TO), comboChoice(ID_INV_MODE) >= 2);
        for (const Product& p : products)
            if (matches(p, comboChoice(ID_INV_MODE), getText(ID_INV_FROM), getText(ID_INV_TO)))
                rows.push_back({ p.id, p.isLow(), { to_string(p.id), p.name, p.category, moneyText(p.price),
                                 to_string(p.getQuantity()), to_string(p.minQuantity), dateText(p.dateAdded) } });
        fillList(ID_INV_LIST, rows);
        break;
    case PAGE_REPORTS:
        for (const Product& p : store.lowProducts())
            rows.push_back({ p.id, true, { to_string(p.id), p.name, p.category, to_string(p.getQuantity()),
                                           to_string(p.minQuantity) } });
        setText(ID_REP_SALES, moneyText(totalSales(sales)));
        setText(ID_REP_BEST, bestSeller(sales));
        setText(ID_REP_PRODUCTS, to_string(products.size()));
        setText(ID_REP_LOW, to_string(rows.size()));
        fillList(ID_REP_LIST, rows);
        break;
    case PAGE_USERS:
        selected[ID_USER_LIST] = 0;
        for (const User& u : store.activeUsers())
            rows.push_back({ (int)rows.size() + 1, false, { u.name, roleName(u.role) } });
        fillList(ID_USER_LIST, rows);
        break;
    default:
        break;
    }
}

void openPage(Page page)
{
    const int firstEdit[] = { ID_LOGIN_NAME, ID_SELL_SEARCH, ID_RET_SEARCH, ID_INV_FROM, ID_REP_EXPORT,
                              ID_USER_NAME, ID_PASS_EDIT };
    currentPage = page;
    showStatus("");
    selected[ID_INV_LIST] = 0;
    showEditProduct();
    refreshPage();
    setText(ID_LOGIN_BUTTON, store.hasAdmin() ? "Login" : "Create Admin account");
    int low = (int)store.lowProducts().size();
    if (page == PAGE_INVENTORY && low > 0)
        showStatus("Warning: " + to_string(low) + " product(s) with low stock (yellow rows).", false);

    for (int i = 0; i < PAGE_COUNT; i++)
        for (HWND handle : pageControls[i])
            ShowWindow(handle, i == page ? SW_SHOW : SW_HIDE);
    for (int i = PAGE_SELL; i <= PAGE_USERS; i++)               // a Seller sees Sell and Returns only
        ShowWindow(control(ID_NAV + i), page != PAGE_LOGIN && (i <= PAGE_RETURNS || store.user.role != Role::Seller));
    ShowWindow(control(ID_LOGOUT), page != PAGE_LOGIN);
    ShowWindow(control(ID_STATUS), SW_SHOW);
    InvalidateRect(window, NULL, TRUE);
    SetFocus(control(firstEdit[page]));
}

// ---------- Buttons ----------

// After every operation: clear the edits if it worked, refresh the tables and show the message.
void finish(const Result& result, const vector<int>& editsToClear = {})
{
    if (result.ok)
        for (int id : editsToClear)
            setText(id, "");
    refreshPage();
    showStatus(result.message, result.ok);
}

void loginClicked()
{
    string name = getText(ID_LOGIN_NAME), password = getText(ID_LOGIN_PASSWORD);
    Result result = { true, "" };
    if (!store.hasAdmin())
        result = store.addUser(name, password, Role::Admin);
    if (result.ok)
        result = store.login(name, password);
    if (result.ok)
        openPage(PAGE_SELL);
    finish(result, { ID_LOGIN_NAME, ID_LOGIN_PASSWORD });
}

void logoutClicked()
{
    store.loggedIn = false;
    selected.clear();
    for (int id : { ID_SELL_SEARCH, ID_SELL_QUANTITY, ID_SELL_DISCOUNT, ID_RET_SEARCH, ID_RET_QUANTITY,
                    ID_INV_FROM, ID_INV_TO, ID_USER_NAME, ID_USER_PASSWORD, ID_PASS_EDIT })
        setText(id, "");
    openPage(PAGE_LOGIN);
}

// Inventory and Reports ask for the password again first.
void menuClicked(Page page)
{
    bool isPrivate = page == PAGE_INVENTORY || page == PAGE_REPORTS;
    bool alreadyIn = currentPage == PAGE_INVENTORY || currentPage == PAGE_REPORTS;
    if (isPrivate && !alreadyIn)
    {
        pageAfterPassword = page;
        passwordAttempts = 3;
        page = PAGE_PASSWORD;
    }
    openPage(page);
}

void passwordClicked()
{
    bool correct = getText(ID_PASS_EDIT) == store.user.password;
    setText(ID_PASS_EDIT, "");
    passwordAttempts--;
    if (correct)
        openPage(pageAfterPassword);
    else if (passwordAttempts == 0)
    {
        openPage(PAGE_SELL);
        showStatus("Wrong password 3 times. The inventory is closed.", false);
    }
    else
        showStatus("Wrong password. Attempts left: " + to_string(passwordAttempts), false);
}

void sellClicked()
{
    int quantity = 0;
    double discount = 0;
    if (selected[ID_SELL_LIST] == 0)
        showStatus("Select a product from the table first.", false);
    else if (readNumber(ID_SELL_QUANTITY, "Quantity", quantity)
             && (getText(ID_SELL_DISCOUNT) == "" || readNumber(ID_SELL_DISCOUNT, "Discount", discount))
             && ask("Sell " + to_string(quantity) + " x " + getText(ID_SELL_PRODUCT) + "?\nTotal: " + getText(ID_SELL_TOTAL)))
        finish(store.sell(selected[ID_SELL_LIST], quantity, discount), { ID_SELL_QUANTITY, ID_SELL_DISCOUNT });
}

void returnClicked()
{
    int quantity = 0, invoice = selected[ID_RET_LIST];
    if (invoice == 0)
        showStatus("Select an invoice from the table first.", false);
    else if (readNumber(ID_RET_QUANTITY, "Quantity", quantity)
             && ask("Return " + to_string(quantity) + " item(s) from invoice " + to_string(invoice) + "?"))
        finish(store.returnItems(invoice, quantity), { ID_RET_QUANTITY });
}

void openInvoiceClicked()
{
    wstring file = wide(invoiceFileName(selected[ID_RET_LIST]));
    if ((INT_PTR)ShellExecuteW(window, L"open", file.c_str(), NULL, NULL, SW_SHOWNORMAL) <= 32)
        showStatus("Select an invoice first, or its file is missing.", false);
}

void clearProductForm()
{
    selected[ID_INV_LIST] = 0;
    showEditProduct();
}

void saveProductClicked(bool isNew)
{
    Product product;
    int quantity = 0;
    if (isNew == (selected[ID_INV_LIST] != 0))
        showStatus(isNew ? "Press Clear first to add a new product." : "Select a product from the table first.", false);
    else if (readNumber(ID_INV_ID, "ID", product.id)
             && readName(ID_INV_NAME, "Name", product.name, NAME_SIZE)
             && readName(ID_INV_CATEGORY, "Category", product.category, CATEGORY_SIZE)
             && readNumber(ID_INV_PRICE, "Price", product.price)
             && readNumber(ID_INV_QUANTITY, "Quantity", quantity)
             && readNumber(ID_INV_MIN, "Low stock limit", product.minQuantity))
    {
        Result result = { false, "Quantity can not be negative." };
        if (product.setQuantity(quantity))
            result = isNew ? store.addProduct(product) : store.updateProduct(product);
        if (result.ok && isNew)
            clearProductForm();
        finish(result);
    }
}

void deleteProductClicked()
{
    if (selected[ID_INV_LIST] == 0)
    {
        showStatus("Select a product from the table first.", false);
        return;
    }
    if (!ask("Delete " + getText(ID_INV_NAME) + "?"))
        return;
    Result result = store.deleteProduct(selected[ID_INV_LIST]);
    if (result.ok)
        clearProductForm();
    finish(result);
}

void addUserClicked()
{
    Role role = comboChoice(ID_USER_ROLE) == 1 ? Role::Manager : Role::Seller;
    finish(store.addUser(getText(ID_USER_NAME), getText(ID_USER_PASSWORD), role), { ID_USER_NAME, ID_USER_PASSWORD });
}

void deleteUserClicked()
{
    vector<User> list = store.activeUsers();
    int row = selected[ID_USER_LIST] - 1;
    string name = row >= 0 && row < (int)list.size() ? list[row].name : "";
    if (name == "")
        showStatus("Select a user from the table first.", false);
    else if (ask("Delete " + name + "?"))
        finish(store.deleteUser(name));
}

void buttonClicked(int id)
{
    if (id > ID_NAV && id < ID_LOGOUT)
        menuClicked((Page)(id - ID_NAV));
    switch (id)
    {
    case ID_LOGOUT:       logoutClicked();              break;
    case ID_LOGIN_BUTTON: loginClicked();               break;
    case ID_PASS_BUTTON:  passwordClicked();            break;
    case ID_SELL_BUTTON:  sellClicked();                break;
    case ID_RET_BUTTON:   returnClicked();              break;
    case ID_RET_OPEN:     openInvoiceClicked();         break;
    case ID_INV_ADD:      saveProductClicked(true);     break;
    case ID_INV_SAVE:     saveProductClicked(false);    break;
    case ID_INV_DELETE:   deleteProductClicked();       break;
    case ID_INV_CLEAR:    clearProductForm(); finish({ true, "" }); break;
    case ID_REP_EXPORT:   finish(store.exportReport()); break;
    case ID_USER_ADD:     addUserClicked();             break;
    case ID_USER_DELETE:  deleteUserClicked();          break;
    }
}

// ---------- The shape of the pages ----------

void createControls()
{
    for (int page = PAGE_SELL; page <= PAGE_USERS; page++)
        addButton(PAGE_LOGIN, ID_NAV + page, PAGE_NAMES[page], 0, 90 + (page - 1) * 46, SIDE, 46, SIDE_BACK);
    addButton(PAGE_LOGIN, ID_LOGOUT, L"Logout", 0, HEIGHT - 56, SIDE, 46, SIDE_BACK);
    addLabel(PAGE_LOGIN, L"", 224, 596, 832, 34, ID_STATUS, GREEN, fontBold);

    addLabel(PAGE_LOGIN, L"Warehouse", 390, 150, 300, 40, 0, DARK, fontTitle);
    addLabel(PAGE_LOGIN, L"Inventory and sales system", 390, 190, 300, 22);
    addLabel(PAGE_LOGIN, L"User name", 390, 236, 300, 18);
    addEdit(PAGE_LOGIN, ID_LOGIN_NAME, 390, 256, 300);
    addLabel(PAGE_LOGIN, L"Password", 390, 298, 300, 18);
    addEdit(PAGE_LOGIN, ID_LOGIN_PASSWORD, 390, 318, 300, L"", ES_PASSWORD);
    addButton(PAGE_LOGIN, ID_LOGIN_BUTTON, L"Login", 390, 370, 300, 40, BLUE);

    addLabel(PAGE_PASSWORD, L"Enter your password again to open this page.", 244, 104, 420, 22);
    addEdit(PAGE_PASSWORD, ID_PASS_EDIT, 244, 136, 260, L"", ES_PASSWORD);
    addButton(PAGE_PASSWORD, ID_PASS_BUTTON, L"Continue", 516, 133, 120, 33, BLUE);

    addEdit(PAGE_SELL, ID_SELL_SEARCH, 236, 92, 536, L"Search by name, category or ID");
    addList(PAGE_SELL, ID_SELL_LIST, { { L"ID", 60 }, { L"Name", 180 }, { L"Category", 120 }, { L"Price", 75 },
            { L"Available", 75 } }, 128, 536, 440);
    addLabel(PAGE_SELL, L"", 816, 94, 224, 44, ID_SELL_PRODUCT, DARK, fontBold);
    addLabel(PAGE_SELL, L"", 816, 140, 224, 44, ID_SELL_INFO);
    addField(PAGE_SELL, L"Quantity", ID_SELL_QUANTITY, 194);
    addField(PAGE_SELL, L"Discount % (0 to 20)", ID_SELL_DISCOUNT, 250);
    addLabel(PAGE_SELL, L"Total", 816, 312, 224, 18);
    addLabel(PAGE_SELL, L"-", 816, 330, 224, 40, ID_SELL_TOTAL, DARK, fontBig);
    addButton(PAGE_SELL, ID_SELL_BUTTON, L"Sell", 816, 386, 224, 40, GREEN);

    addEdit(PAGE_RETURNS, ID_RET_SEARCH, 236, 92, 536, L"Search by invoice number or product");
    addList(PAGE_RETURNS, ID_RET_LIST, { { L"Invoice", 56 }, { L"Date", 92 }, { L"Product", 106 }, { L"Sold", 42 },
            { L"Returned", 68 }, { L"Net total", 76 }, { L"Seller", 68 } }, 128, 536, 440);
    addLabel(PAGE_RETURNS, L"", 816, 94, 224, 22, ID_RET_PRODUCT, DARK, fontBold);
    addLabel(PAGE_RETURNS, L"", 816, 122, 224, 110, ID_RET_INFO);
    addField(PAGE_RETURNS, L"Quantity to return", ID_RET_QUANTITY, 244);
    addButton(PAGE_RETURNS, ID_RET_BUTTON, L"Return items", 816, 306, 224, 40, BLUE);
    addButton(PAGE_RETURNS, ID_RET_OPEN, L"Open invoice file", 816, 356, 224, 36, GRAY);

    addCombo(PAGE_INVENTORY, ID_INV_MODE, { L"Name or category", L"ID", L"Price range", L"Quantity range" }, 236, 92, 140);
    addEdit(PAGE_INVENTORY, ID_INV_FROM, 384, 92, 110, L"Search / from");
    addEdit(PAGE_INVENTORY, ID_INV_TO, 502, 92, 80, L"To");
    addCombo(PAGE_INVENTORY, ID_INV_SORT, { L"Sort: category, price", L"Sort: name", L"Sort: ID", L"Sort: price",
             L"Sort: quantity" }, 590, 92, 182);
    addList(PAGE_INVENTORY, ID_INV_LIST, { { L"ID", 46 }, { L"Name", 118 }, { L"Category", 86 }, { L"Price", 72 },
            { L"Qty", 48 }, { L"Min", 44 }, { L"Added", 92 } }, 128, 536, 440);
    const wchar_t* fields[] = { L"ID", L"Name", L"Category", L"Price", L"Quantity", L"Low stock limit" };
    for (int i = 0; i < 6; i++)
        addField(PAGE_INVENTORY, fields[i], ID_INV_ID + i, 90 + i * 52);
    addButton(PAGE_INVENTORY, ID_INV_ADD, L"Add new", 816, 412, 224, 34, GREEN);
    addButton(PAGE_INVENTORY, ID_INV_SAVE, L"Save changes", 816, 452, 224, 34, BLUE);
    addButton(PAGE_INVENTORY, ID_INV_DELETE, L"Delete", 816, 492, 108, 34, RED);
    addButton(PAGE_INVENTORY, ID_INV_CLEAR, L"Clear", 932, 492, 108, 34, GRAY);

    const wchar_t* captions[] = { L"Total sales after returns", L"Best-selling product", L"Products", L"Low stock" };
    for (int i = 0; i < 4; i++)
    {
        addLabel(PAGE_REPORTS, captions[i], 236 + i * 212, 92, 172, 18);
        addLabel(PAGE_REPORTS, L"", 236 + i * 212, 116, 172, 46, ID_REP_SALES + i, DARK, i == 1 ? fontBold : fontBig);
    }
    addLabel(PAGE_REPORTS, L"Low stock products", 236, 206, 300, 22, 0, DARK, fontBold);
    addButton(PAGE_REPORTS, ID_REP_EXPORT, L"Export report.csv", 864, 200, 180, 34, BLUE);
    addList(PAGE_REPORTS, ID_REP_LIST, { { L"ID", 90 }, { L"Name", 280 }, { L"Category", 200 }, { L"Quantity", 105 },
            { L"Minimum", 105 } }, 244, 808, 324);

    addList(PAGE_USERS, ID_USER_LIST, { { L"Name", 300 }, { L"Role", 200 } }, 92, 536, 476);
    addField(PAGE_USERS, L"User name", ID_USER_NAME, 90);
    addField(PAGE_USERS, L"Password", ID_USER_PASSWORD, 142, ES_PASSWORD);
    addLabel(PAGE_USERS, L"Role", 816, 194, 224, 18);
    addCombo(PAGE_USERS, ID_USER_ROLE, { L"Seller", L"Manager" }, 816, 213, 224);
    addButton(PAGE_USERS, ID_USER_ADD, L"Add user", 816, 262, 224, 36, GREEN);
    addButton(PAGE_USERS, ID_USER_DELETE, L"Delete selected user", 816, 306, 224, 36, RED);
}

// ---------- Drawing ----------

// A box with round corners.
void drawBox(HDC dc, RECT area, COLORREF fill, COLORREF line)
{
    HPEN pen = CreatePen(PS_SOLID, 1, line);
    HBRUSH brush = CreateSolidBrush(fill);
    HGDIOBJ oldPen = SelectObject(dc, pen), oldBrush = SelectObject(dc, brush);
    RoundRect(dc, area.left, area.top, area.right, area.bottom, S(9), S(9));
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
}

void drawCard(HDC dc, int x, int y, int w, int h)
{
    drawBox(dc, { S(x), S(y), S(x + w), S(y + h) }, WHITE, LINE);
}

void drawText(HDC dc, const wstring& text, RECT area, HFONT font, COLORREF color, UINT align = DT_LEFT)
{
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, text.c_str(), -1, &area, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS | align);
    SelectObject(dc, oldFont);
}

void paintWindow()
{
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);
    FillRect(dc, &paint.rcPaint, brushBack);
    if (currentPage == PAGE_LOGIN)
        drawCard(dc, 360, 126, 360, 320);
    else
    {
        RECT side = { 0, 0, S(SIDE), S(HEIGHT) };
        HBRUSH brush = CreateSolidBrush(SIDE_BACK);
        FillRect(dc, &side, brush);
        DeleteObject(brush);
        string who = string(store.user.name) + " (" + roleName(store.user.role) + ")";
        drawText(dc, L"Warehouse", { S(24), S(20), S(190), S(54) }, fontTitle, WHITE);
        drawText(dc, wide(who), { S(24), S(54), S(190), S(74) }, fontNormal, SIDE_TEXT);
        drawText(dc, PAGE_NAMES[currentPage], { S(224), S(24), S(700), S(64) }, fontTitle, DARK);

        if (currentPage == PAGE_REPORTS)
        {
            for (int i = 0; i < 4; i++)
                drawCard(dc, 224 + i * 212, 80, 196, 96);
            drawCard(dc, 224, 190, 832, 392);
        }
        else if (currentPage == PAGE_PASSWORD)
            drawCard(dc, 224, 80, 832, 110);
        else
        {
            drawCard(dc, 224, 80, 560, 502);
            drawCard(dc, 800, 80, 256, 502);
        }
    }
    EndPaint(window, &paint);
}

void drawButton(const DRAWITEMSTRUCT& item)
{
    int id = (int)item.CtlID;
    bool menu = id > ID_NAV && id <= ID_LOGOUT;
    COLORREF color = colors[item.hwndItem];
    if (menu && id == ID_NAV + (currentPage == PAGE_PASSWORD ? pageAfterPassword : currentPage))
        color = SIDE_ACTIVE;
    if (item.itemState & ODS_SELECTED)              // darker while it is pressed
        color = RGB(GetRValue(color) * 8 / 10, GetGValue(color) * 8 / 10, GetBValue(color) * 8 / 10);

    RECT area = item.rcItem;
    HBRUSH brush = CreateSolidBrush(menu ? color : WHITE);
    FillRect(item.hDC, &area, brush);
    DeleteObject(brush);
    if (!menu)
        drawBox(item.hDC, area, color, color);

    wchar_t text[64];
    GetWindowTextW(item.hwndItem, text, 64);
    RECT textArea = area;
    if (menu)
        textArea.left += S(24);
    drawText(item.hDC, text, textArea, fontBold, WHITE, menu ? DT_LEFT : DT_CENTER);
    if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT))
    {
        InflateRect(&area, -S(4), -S(4));
        DrawFocusRect(item.hDC, &area);
    }
}

// ---------- Events ----------

void enterPressed()
{
    int id = GetDlgCtrlID(GetFocus());
    if (colors.count(GetFocus()))                   // the focus is on a button
        buttonClicked(id);
    else if (currentPage == PAGE_LOGIN)
        loginClicked();
    else if (currentPage == PAGE_PASSWORD)
        passwordClicked();
    else if (id == ID_SELL_QUANTITY || id == ID_SELL_DISCOUNT)
        sellClicked();
    else if (id == ID_RET_QUANTITY)
        returnClicked();
}

void commandReceived(int id, int event)
{
    if (id == IDOK)
        enterPressed();
    else if (event == BN_CLICKED)
        buttonClicked(id);
    else if (event == EN_CHANGE && (id == ID_SELL_QUANTITY || id == ID_SELL_DISCOUNT))
        showSellProduct();
    else if ((event == EN_CHANGE && (id == ID_SELL_SEARCH || id == ID_RET_SEARCH || id == ID_INV_FROM || id == ID_INV_TO))
             || (event == CBN_SELCHANGE && (id == ID_INV_MODE || id == ID_INV_SORT)))
        refreshPage();
}

LRESULT notifyReceived(LPARAM lParam)
{
    NMHDR* header = (NMHDR*)lParam;
    int id = (int)header->idFrom;
    if (header->code == LVN_ITEMCHANGED && !filling)
    {
        NMLISTVIEW* change = (NMLISTVIEW*)lParam;
        if ((change->uNewState & LVIS_SELECTED) && !(change->uOldState & LVIS_SELECTED))
        {
            selected[id] = abs((int)change->lParam);
            if (id == ID_SELL_LIST)
                showSellProduct();
            else if (id == ID_RET_LIST)
                showReturnInvoice();
            else if (id == ID_INV_LIST)
                showEditProduct();
        }
    }
    else if (header->code == NM_CUSTOMDRAW && id >= ID_SELL_SEARCH)
    {
        NMLVCUSTOMDRAW* draw = (NMLVCUSTOMDRAW*)lParam;
        if (draw->nmcd.dwDrawStage == CDDS_PREPAINT)
            return CDRF_NOTIFYITEMDRAW;
        if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT && (int)draw->nmcd.lItemlParam < 0)
            draw->clrTextBk = YELLOW;
    }
    return CDRF_DODEFAULT;
}

LRESULT CALLBACK windowProc(HWND handle, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:    commandReceived(LOWORD(wParam), HIWORD(wParam)); return 0;
    case WM_NOTIFY:     return notifyReceived(lParam);
    case WM_DRAWITEM:   drawButton(*(DRAWITEMSTRUCT*)lParam); return TRUE;
    case WM_ERASEBKGND: return 1;                   // paintWindow draws everything
    case WM_PAINT:      paintWindow(); return 0;
    case WM_DESTROY:    PostQuitMessage(0); return 0;
    case WM_CTLCOLORSTATIC:
    {
        bool status = (HWND)lParam == control(ID_STATUS);
        SetTextColor((HDC)wParam, colors.count((HWND)lParam) ? colors[(HWND)lParam] : DARK);
        SetBkColor((HDC)wParam, status ? BACK : WHITE);
        return (LRESULT)(status ? brushBack : brushWhite);
    }
    }
    return DefWindowProcW(handle, message, wParam, lParam);
}

// ---------- Start ----------

HFONT makeFont(int size, int weight)
{
    return CreateFontW(-S(size), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
}

// Follows the zoom of Windows, but never bigger than the screen.
void chooseScale()
{
    HDC dc = GetDC(NULL);
    scale = GetDeviceCaps(dc, LOGPIXELSX) / 96.0;
    ReleaseDC(NULL, dc);
    RECT area;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    scale = min(scale, min((area.right - area.left) / (WIDTH + 20.0), (area.bottom - area.top) / (HEIGHT + 45.0)));
}

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ LPWSTR, _In_ int show)
{
    // The data files are always beside the program.
    wchar_t path[1024];
    wstring folder(path, GetModuleFileNameW(NULL, path, 1024));
    SetCurrentDirectoryW(folder.substr(0, folder.find_last_of(L'\\')).c_str());

    // Two open copies could write on each other's data, so only one can open.
    CreateMutexW(NULL, TRUE, L"WarehouseUI_single_instance");
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        MessageBoxW(NULL, L"Warehouse is already open.", L"Warehouse", MB_OK);
        return 0;
    }

    SetProcessDPIAware();
    chooseScale();
    fontNormal = makeFont(14, FW_NORMAL);
    fontBold = makeFont(15, FW_SEMIBOLD);
    fontTitle = makeFont(24, FW_SEMIBOLD);
    fontBig = makeFont(26, FW_SEMIBOLD);
    brushBack = CreateSolidBrush(BACK);
    brushWhite = CreateSolidBrush(WHITE);

    WNDCLASSW type = {};
    type.lpfnWndProc = windowProc;
    type.hInstance = instance;
    type.hCursor = LoadCursorW(NULL, IDC_ARROW);
    type.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    type.lpszClassName = L"WarehouseUI";
    RegisterClassW(&type);

    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT area = { 0, 0, S(WIDTH), S(HEIGHT) };
    AdjustWindowRect(&area, style, FALSE);
    window = CreateWindowExW(0, L"WarehouseUI", L"Warehouse", style, CW_USEDEFAULT, CW_USEDEFAULT,
                             area.right - area.left, area.bottom - area.top, NULL, NULL, instance, NULL);
    createControls();
    string warnings = store.startupWarnings();
    openPage(PAGE_LOGIN);
    if (warnings != "")
        showStatus(warnings, false);
    else if (!store.hasAdmin())
        showStatus("There is no Admin yet. Choose a name and a password for the Admin account.");
    ShowWindow(window, show);

    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0)
        if (!IsDialogMessageW(window, &message))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    return 0;
}
