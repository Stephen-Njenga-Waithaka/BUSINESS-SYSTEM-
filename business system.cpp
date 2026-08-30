#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

struct Product {
    int id;
    char name[50];
    int stock;
    float buyPrice;
    float sellPrice;
};

enum ControlId {
    IDC_USERNAME = 101,
    IDC_PASSWORD = 102,
    IDC_LOGIN = 103,
    IDC_PRODUCT_ID = 201,
    IDC_PRODUCT_NAME = 202,
    IDC_STOCK_QTY = 203,
    IDC_BUY_PRICE = 204,
    IDC_SELL_PRICE = 205,
    IDC_SALE_QTY = 206,
    IDC_NEW_PASSWORD = 207,
    IDC_RESTOCK = 301,
    IDC_SALE = 302,
    IDC_INVENTORY = 303,
    IDC_REPORT = 304,
    IDC_CHANGE_PASSWORD = 305,
    IDC_REFRESH = 306,
    IDC_STATUS = 401,
    IDC_OUTPUT = 402
};

char adminUser[20] = "admin";
char adminPass[20] = "1234";
char staffUser[20] = "staff";
char staffPass[20] = "0000";

Product shop[100];
int productCount = 0;
int currentRole = 0;
float totalEarnings = 0.0f;
float totalSpending = 0.0f;
float dailyRevenue = 0.0f;
HWND gOutput = NULL;
HWND gStatus = NULL;

// UI Styling
HFONT gTitleFont = NULL;
HFONT gLabelFont = NULL;
HFONT gNormalFont = NULL;
HBRUSH gBgBrush = NULL;
HBRUSH gPrimaryBrush = NULL;
COLORREF gPrimaryColor = 0x0F766E;
COLORREF gBgColor = 0xF4F6F8;
COLORREF gTextColor = 0x172033;

void trimTrailingWhitespace(char* text) {
    int len = (int)strlen(text);
    while (len > 0 && (text[len - 1] == ' ' || text[len - 1] == '\t' ||
        text[len - 1] == '\r' || text[len - 1] == '\n')) {
        text[len - 1] = '\0';
        len--;
    }
}

void initializeUIFonts() {
    gTitleFont = CreateFontA(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    gLabelFont = CreateFontA(13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    gNormalFont = CreateFontA(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    gBgBrush = CreateSolidBrush(gBgColor);
    gPrimaryBrush = CreateSolidBrush(gPrimaryColor);
}

void generateID(char* code) {
    const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    for (int i = 0; i < 8; i++) {
        code[i] = charset[rand() % 36];
    }
    code[8] = '\0';
}

void saveCredentials() {
    FILE* f = fopen("credentials.txt", "w");
    if (!f) {
        return;
    }
    fprintf(f, "%s %s\n%s %s", adminUser, adminPass, staffUser, staffPass);
    fclose(f);
}

void loadCredentials() {
    FILE* f = fopen("credentials.txt", "r");
    if (!f) {
        saveCredentials();
        return;
    }

    if (fscanf(f, "%19s %19s %19s %19s", adminUser, adminPass, staffUser, staffPass) != 4) {
        strcpy(adminUser, "admin");
        strcpy(adminPass, "1234");
        strcpy(staffUser, "staff");
        strcpy(staffPass, "0000");
        fclose(f);
        saveCredentials();
        return;
    }

    fclose(f);
}

void logToExcel(const char* transID, int prodID, const char* name, int qty, float price, const char* type) {
    FILE* f = fopen("MONTHLY_AUDIT_LOG.csv", "a");
    if (!f) {
        return;
    }

    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    fseek(f, 0, SEEK_END);
    if (ftell(f) == 0) {
        fprintf(f, "Date,Time,TransID,Type,ProdID,Name,Qty,Total_KSh,VAT_16\n");
    }

    {
        float total = qty * price;
        fprintf(f, "%02d/%02d/%d,%02d:%02d,SNW-%s,%s,%d,%s,%d,%.2f,%.2f\n",
            t->tm_mday, t->tm_mon + 1, t->tm_year + 1900, t->tm_hour, t->tm_min,
            transID, type, prodID, name, qty, total, total * 0.16f);
    }

    fclose(f);
}

void generateReceipt(const char* transID, Product p, int qty) {
    char filename[64];
    FILE* f;
    time_t now;

    sprintf(filename, "Receipt_SNW_%s.txt", transID);
    f = fopen(filename, "w");
    if (!f) {
        return;
    }

    now = time(NULL);
    fprintf(f, "==================================\n");
    fprintf(f, "        SNW COLLECTIONS LTD       \n");
    fprintf(f, "    KRA PIN: A00XXXXXXXXXXXX      \n");
    fprintf(f, "==================================\n");
    fprintf(f, "RECEIPT ID: SNW-%s\nDATE: %s", transID, ctime(&now));
    fprintf(f, "----------------------------------\n");
    fprintf(f, "ITEM: %s\nQTY: %d\nPRICE: KSh %.2f\nTOTAL: KSh %.2f\n",
        p.name, qty, p.sellPrice, qty * p.sellPrice);
    fprintf(f, "VAT (16%%) Included\n");
    fprintf(f, "----------------------------------\n");
    fprintf(f, "   THANK YOU FOR SHOPPING!\n");
    fprintf(f, "==================================\n");
    fclose(f);
}

void createBackup(Product p[], int count, float earn, float spend) {
    char backupName[100];
    FILE* f;
    time_t now = time(NULL);

    sprintf(backupName, "backup_%ld.txt", (long)now);
    f = fopen(backupName, "w");
    if (!f) {
        return;
    }

    fprintf(f, "%.2f %.2f %d\n", earn, spend, count);
    for (int i = 0; i < count; i++) {
        fprintf(f, "%d | %s | %d | %.2f | %.2f\n",
            p[i].id, p[i].name, p[i].stock, p[i].buyPrice, p[i].sellPrice);
    }
    fclose(f);
}

void saveBusinessData(Product p[], int count, float earn, float spend) {
    FILE* f = fopen("business_data.txt", "w");
    if (!f) {
        return;
    }

    fprintf(f, "%.2f %.2f %d\n", earn, spend, count);
    for (int i = 0; i < count; i++) {
        fprintf(f, "%d | %s | %d | %.2f | %.2f\n",
            p[i].id, p[i].name, p[i].stock, p[i].buyPrice, p[i].sellPrice);
    }
    fclose(f);
}

void loadBusinessData() {
    FILE* f = fopen("business_data.txt", "r");
    int loadedCount = 0;

    if (!f) {
        return;
    }

    if (fscanf(f, "%f %f %d\n", &totalEarnings, &totalSpending, &loadedCount) != 3 ||
        loadedCount < 0 || loadedCount > 100) {
        totalEarnings = 0.0f;
        totalSpending = 0.0f;
        productCount = 0;
        fclose(f);
        return;
    }

    productCount = 0;
    for (int i = 0; i < loadedCount; i++) {
        Product loadedProduct;

        if (fscanf(f, "%d | %49[^|] | %d | %f | %f\n",
            &loadedProduct.id, loadedProduct.name, &loadedProduct.stock,
            &loadedProduct.buyPrice, &loadedProduct.sellPrice) != 5) {
            break;
        }

        trimTrailingWhitespace(loadedProduct.name);
        if (loadedProduct.name[0] == '\0' || loadedProduct.stock < 0 ||
            loadedProduct.buyPrice < 0.0f || loadedProduct.sellPrice < 0.0f) {
            continue;
        }

        shop[productCount++] = loadedProduct;
    }

    fclose(f);
}

void setStatus(const char* text) {
    SetWindowTextA(gStatus, text);
}

void setOutput(const char* text) {
    SetWindowTextA(gOutput, text);
}

void appendOutput(const char* text) {
    int length = GetWindowTextLengthA(gOutput);
    SendMessageA(gOutput, EM_SETSEL, (WPARAM)length, (LPARAM)length);
    SendMessageA(gOutput, EM_REPLACESEL, 0, (LPARAM)text);
}

void clearInput(HWND hwnd, int id) {
    SetWindowTextA(GetDlgItem(hwnd, id), "");
}

void clearTransactionFields(HWND hwnd) {
    clearInput(hwnd, IDC_PRODUCT_ID);
    clearInput(hwnd, IDC_PRODUCT_NAME);
    clearInput(hwnd, IDC_STOCK_QTY);
    clearInput(hwnd, IDC_BUY_PRICE);
    clearInput(hwnd, IDC_SELL_PRICE);
    clearInput(hwnd, IDC_SALE_QTY);
}

void getText(HWND hwnd, int id, char* buffer, int size) {
    GetWindowTextA(GetDlgItem(hwnd, id), buffer, size);
}

int getIntField(HWND hwnd, int id, int* value) {
    char buffer[64];
    char* endPtr;
    long parsed;

    getText(hwnd, id, buffer, sizeof(buffer));
    if (buffer[0] == '\0') {
        return 0;
    }

    parsed = strtol(buffer, &endPtr, 10);
    if (*endPtr != '\0') {
        return 0;
    }

    *value = (int)parsed;
    return 1;
}

int getFloatField(HWND hwnd, int id, float* value) {
    char buffer[64];
    char* endPtr;
    double parsed;

    getText(hwnd, id, buffer, sizeof(buffer));
    if (buffer[0] == '\0') {
        return 0;
    }

    parsed = strtod(buffer, &endPtr);
    if (*endPtr != '\0') {
        return 0;
    }

    *value = (float)parsed;
    return 1;
}

Product* findProductById(int id) {
    for (int i = 0; i < productCount; i++) {
        if (shop[i].id == id) {
            return &shop[i];
        }
    }
    return NULL;
}

void refreshSummary() {
    char buffer[256];
    sprintf(buffer,
        "Logged in: %s | Products: %d | Daily Sales: KSh %.2f | Profit: KSh %.2f",
        currentRole == 1 ? "Admin" : (currentRole == 2 ? "Staff" : "Guest"),
        productCount, dailyRevenue, totalEarnings - totalSpending);
    setStatus(buffer);
}

void showInventory() {
    char buffer[8192];
    int offset = 0;

    offset += sprintf(buffer + offset, "ID   Name                     Stock   Buy       Sell\r\n");
    offset += sprintf(buffer + offset, "------------------------------------------------------\r\n");

    for (int i = 0; i < productCount && offset < (int)sizeof(buffer) - 120; i++) {
        offset += sprintf(buffer + offset, "%-4d %-24s %-7d %-9.2f %.2f\r\n",
            shop[i].id, shop[i].name, shop[i].stock, shop[i].buyPrice, shop[i].sellPrice);
    }

    if (productCount == 0) {
        offset += sprintf(buffer + offset, "No products in inventory yet.\r\n");
    }

    setOutput(buffer);
    refreshSummary();
}

void showReport() {
    char buffer[512];
    sprintf(buffer,
        "BUSINESS PERFORMANCE\r\n\r\n"
        "Total Sales: KSh %.2f\r\n"
        "Total Costs: KSh %.2f\r\n"
        "Net Profit:  KSh %.2f\r\n"
        "Daily Sales: KSh %.2f\r\n",
        totalEarnings, totalSpending, totalEarnings - totalSpending, dailyRevenue);
    setOutput(buffer);
    refreshSummary();
}

void showLowStockAlert(HWND hwnd) {
    char buffer[1024];
    int offset = 0;
    int found = 0;

    offset += sprintf(buffer + offset, "Low stock items:\n");
    for (int i = 0; i < productCount && offset < (int)sizeof(buffer) - 80; i++) {
        if (shop[i].stock < 5) {
            offset += sprintf(buffer + offset, "- %s (Qty: %d)\n", shop[i].name, shop[i].stock);
            found = 1;
        }
    }

    if (found) {
        MessageBoxA(hwnd, buffer, "Stock Alert", MB_OK | MB_ICONWARNING);
    }
}

void setLoggedInState(HWND hwnd, int loggedIn) {
    int ids[] = {
        IDC_PRODUCT_ID, IDC_PRODUCT_NAME, IDC_STOCK_QTY, IDC_BUY_PRICE, IDC_SELL_PRICE,
        IDC_SALE_QTY, IDC_NEW_PASSWORD, IDC_RESTOCK, IDC_SALE, IDC_INVENTORY,
        IDC_REPORT, IDC_CHANGE_PASSWORD, IDC_REFRESH
    };
    int count = sizeof(ids) / sizeof(ids[0]);

    for (int i = 0; i < count; i++) {
        EnableWindow(GetDlgItem(hwnd, ids[i]), loggedIn);
    }

    if (loggedIn && currentRole != 1) {
        EnableWindow(GetDlgItem(hwnd, IDC_RESTOCK), FALSE);
        EnableWindow(GetDlgItem(hwnd, IDC_REPORT), FALSE);
    }
}

void handleLogin(HWND hwnd) {
    char username[32];
    char password[32];

    getText(hwnd, IDC_USERNAME, username, sizeof(username));
    getText(hwnd, IDC_PASSWORD, password, sizeof(password));

    if (strcmp(username, adminUser) == 0 && strcmp(password, adminPass) == 0) {
        currentRole = 1;
    } else if (strcmp(username, staffUser) == 0 && strcmp(password, staffPass) == 0) {
        currentRole = 2;
    } else {
        MessageBoxA(hwnd, "Invalid username or password.", "Login Failed", MB_OK | MB_ICONERROR);
        return;
    }

    setLoggedInState(hwnd, 1);
    clearInput(hwnd, IDC_PASSWORD);
    showInventory();
    showLowStockAlert(hwnd);
    refreshSummary();
    MessageBoxA(hwnd, currentRole == 1 ? "Admin login successful." : "Staff login successful.",
        "Welcome", MB_OK | MB_ICONINFORMATION);
}

void handleRestock(HWND hwnd) {
    int id;
    int qty;
    float buyPrice = 0.0f;
    float sellPrice = 0.0f;
    char name[50];
    char transID[10];
    Product* product;

    if (currentRole != 1) {
        MessageBoxA(hwnd, "Only admin can restock products.", "Access Denied", MB_OK | MB_ICONWARNING);
        return;
    }

    if (!getIntField(hwnd, IDC_PRODUCT_ID, &id) || !getIntField(hwnd, IDC_STOCK_QTY, &qty) || qty <= 0) {
        MessageBoxA(hwnd, "Enter a valid Product ID and stock quantity.", "Input Error", MB_OK | MB_ICONERROR);
        return;
    }

    product = findProductById(id);
    if (product) {
        product->stock += qty;
        if (getFloatField(hwnd, IDC_BUY_PRICE, &buyPrice) && buyPrice > 0.0f) {
            product->buyPrice = buyPrice;
        }
        if (getFloatField(hwnd, IDC_SELL_PRICE, &sellPrice) && sellPrice > 0.0f) {
            product->sellPrice = sellPrice;
        }
        totalSpending += product->buyPrice * qty;
        generateID(transID);
        logToExcel(transID, product->id, product->name, qty, product->buyPrice, "RESTOCK");
        MessageBoxA(hwnd, "Product restocked successfully.", "Restock", MB_OK | MB_ICONINFORMATION);
    } else {
        if (productCount >= 100) {
            MessageBoxA(hwnd, "Inventory limit reached.", "System Full", MB_OK | MB_ICONERROR);
            return;
        }

        getText(hwnd, IDC_PRODUCT_NAME, name, sizeof(name));
        if (name[0] == '\0' ||
            !getFloatField(hwnd, IDC_BUY_PRICE, &buyPrice) ||
            !getFloatField(hwnd, IDC_SELL_PRICE, &sellPrice)) {
            MessageBoxA(hwnd, "For a new product, fill Name, Buy Price, and Sell Price.", "Input Error", MB_OK | MB_ICONERROR);
            return;
        }

        shop[productCount].id = id;
        strcpy(shop[productCount].name, name);
        shop[productCount].stock = qty;
        shop[productCount].buyPrice = buyPrice;
        shop[productCount].sellPrice = sellPrice;
        totalSpending += buyPrice * qty;
        generateID(transID);
        logToExcel(transID, id, name, qty, buyPrice, "INITIAL_STOCK");
        productCount++;
        MessageBoxA(hwnd, "New product added to inventory.", "Restock", MB_OK | MB_ICONINFORMATION);
    }

    clearTransactionFields(hwnd);
    showInventory();
    showLowStockAlert(hwnd);
}

void handleSale(HWND hwnd) {
    int id;
    int qty;
    char transID[10];
    Product* product;

    if (currentRole == 0) {
        MessageBoxA(hwnd, "Log in first.", "Access Denied", MB_OK | MB_ICONWARNING);
        return;
    }

    if (!getIntField(hwnd, IDC_PRODUCT_ID, &id) || !getIntField(hwnd, IDC_SALE_QTY, &qty) || qty <= 0) {
        MessageBoxA(hwnd, "Enter a valid Product ID and sale quantity.", "Input Error", MB_OK | MB_ICONERROR);
        return;
    }

    product = findProductById(id);
    if (!product) {
        MessageBoxA(hwnd, "Product not found.", "Sale Error", MB_OK | MB_ICONERROR);
        return;
    }

    if (product->stock < qty) {
        MessageBoxA(hwnd, "Insufficient stock for this sale.", "Sale Error", MB_OK | MB_ICONWARNING);
        return;
    }

    product->stock -= qty;
    totalEarnings += product->sellPrice * qty;
    dailyRevenue += product->sellPrice * qty;
    generateID(transID);
    logToExcel(transID, product->id, product->name, qty, product->sellPrice, "SALE");
    generateReceipt(transID, *product, qty);

    {
        char message[256];
        sprintf(message, "Sale recorded. Receipt: SNW-%s", transID);
        MessageBoxA(hwnd, message, "Sale Success", MB_OK | MB_ICONINFORMATION);
    }

    clearInput(hwnd, IDC_PRODUCT_ID);
    clearInput(hwnd, IDC_SALE_QTY);
    showInventory();
    showLowStockAlert(hwnd);
}

void handleChangePassword(HWND hwnd) {
    char newPassword[20];

    if (currentRole == 0) {
        MessageBoxA(hwnd, "Log in first.", "Access Denied", MB_OK | MB_ICONWARNING);
        return;
    }

    getText(hwnd, IDC_NEW_PASSWORD, newPassword, sizeof(newPassword));
    if (newPassword[0] == '\0') {
        MessageBoxA(hwnd, "Enter a new password first.", "Input Error", MB_OK | MB_ICONERROR);
        return;
    }

    if (currentRole == 1) {
        strcpy(adminPass, newPassword);
    } else {
        strcpy(staffPass, newPassword);
    }
    saveCredentials();
    clearInput(hwnd, IDC_NEW_PASSWORD);
    MessageBoxA(hwnd, "Password updated successfully.", "Password Changed", MB_OK | MB_ICONINFORMATION);
}

void createLabel(HWND hwnd, const char* text, int x, int y, int w, int h) {
    HWND label = CreateWindowA("STATIC", text, WS_VISIBLE | WS_CHILD,
        x, y, w, h, hwnd, NULL, NULL, NULL);
    if (label && gLabelFont) {
        SendMessageA(label, WM_SETFONT, (WPARAM)gLabelFont, TRUE);
    }
}

void createMainControls(HWND hwnd) {
    HWND titleLabel = CreateWindowA("STATIC", "SNW Business Manager", WS_VISIBLE | WS_CHILD,
        20, 15, 260, 25, hwnd, NULL, NULL, NULL);
    if (titleLabel && gTitleFont) {
        SendMessageA(titleLabel, WM_SETFONT, (WPARAM)gTitleFont, TRUE);
    }

    createLabel(hwnd, "Username", 20, 55, 70, 20);
    HWND userEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER,
        95, 52, 120, 24, hwnd, (HMENU)IDC_USERNAME, NULL, NULL);
    if (userEdit && gNormalFont) SendMessageA(userEdit, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    createLabel(hwnd, "Password", 230, 55, 70, 20);
    HWND passEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_PASSWORD,
        305, 52, 120, 24, hwnd, (HMENU)IDC_PASSWORD, NULL, NULL);
    if (passEdit && gNormalFont) SendMessageA(passEdit, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    HWND loginBtn = CreateWindowA("BUTTON", "Login", WS_VISIBLE | WS_CHILD,
        440, 50, 100, 28, hwnd, (HMENU)IDC_LOGIN, NULL, NULL);
    if (loginBtn && gNormalFont) SendMessageA(loginBtn, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    createLabel(hwnd, "Product ID", 20, 100, 80, 20);
    HWND idEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER,
        95, 97, 100, 24, hwnd, (HMENU)IDC_PRODUCT_ID, NULL, NULL);
    if (idEdit && gNormalFont) SendMessageA(idEdit, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    createLabel(hwnd, "Name", 210, 100, 45, 20);
    HWND nameEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER,
        255, 97, 170, 24, hwnd, (HMENU)IDC_PRODUCT_NAME, NULL, NULL);
    if (nameEdit && gNormalFont) SendMessageA(nameEdit, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    createLabel(hwnd, "Stock Qty", 440, 100, 65, 20);
    HWND stockEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER,
        505, 97, 80, 24, hwnd, (HMENU)IDC_STOCK_QTY, NULL, NULL);
    if (stockEdit && gNormalFont) SendMessageA(stockEdit, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    createLabel(hwnd, "Buy Price", 20, 135, 80, 20);
    HWND buyEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER,
        95, 132, 100, 24, hwnd, (HMENU)IDC_BUY_PRICE, NULL, NULL);
    if (buyEdit && gNormalFont) SendMessageA(buyEdit, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    createLabel(hwnd, "Sell Price", 210, 135, 80, 20);
    HWND sellEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER,
        285, 132, 100, 24, hwnd, (HMENU)IDC_SELL_PRICE, NULL, NULL);
    if (sellEdit && gNormalFont) SendMessageA(sellEdit, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    createLabel(hwnd, "Sale Qty", 400, 135, 60, 20);
    HWND saleQtyEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER,
        460, 132, 80, 24, hwnd, (HMENU)IDC_SALE_QTY, NULL, NULL);
    if (saleQtyEdit && gNormalFont) SendMessageA(saleQtyEdit, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    HWND restockBtn = CreateWindowA("BUTTON", "Restock / Add", WS_VISIBLE | WS_CHILD,
        20, 175, 130, 30, hwnd, (HMENU)IDC_RESTOCK, NULL, NULL);
    if (restockBtn && gNormalFont) SendMessageA(restockBtn, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    HWND saleBtn = CreateWindowA("BUTTON", "Record Sale", WS_VISIBLE | WS_CHILD,
        160, 175, 130, 30, hwnd, (HMENU)IDC_SALE, NULL, NULL);
    if (saleBtn && gNormalFont) SendMessageA(saleBtn, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    HWND invBtn = CreateWindowA("BUTTON", "Show Inventory", WS_VISIBLE | WS_CHILD,
        300, 175, 130, 30, hwnd, (HMENU)IDC_INVENTORY, NULL, NULL);
    if (invBtn && gNormalFont) SendMessageA(invBtn, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    HWND reportBtn = CreateWindowA("BUTTON", "Admin Report", WS_VISIBLE | WS_CHILD,
        440, 175, 110, 30, hwnd, (HMENU)IDC_REPORT, NULL, NULL);
    if (reportBtn && gNormalFont) SendMessageA(reportBtn, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    HWND refreshBtn = CreateWindowA("BUTTON", "Refresh", WS_VISIBLE | WS_CHILD,
        560, 175, 90, 30, hwnd, (HMENU)IDC_REFRESH, NULL, NULL);
    if (refreshBtn && gNormalFont) SendMessageA(refreshBtn, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    createLabel(hwnd, "New Password", 20, 220, 90, 20);
    HWND newPassEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_PASSWORD,
        115, 217, 180, 24, hwnd, (HMENU)IDC_NEW_PASSWORD, NULL, NULL);
    if (newPassEdit && gNormalFont) SendMessageA(newPassEdit, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    HWND changePassBtn = CreateWindowA("BUTTON", "Change Password", WS_VISIBLE | WS_CHILD,
        310, 215, 140, 28, hwnd, (HMENU)IDC_CHANGE_PASSWORD, NULL, NULL);
    if (changePassBtn && gNormalFont) SendMessageA(changePassBtn, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    gStatus = CreateWindowA("STATIC", "Log in to begin.", WS_VISIBLE | WS_CHILD,
        20, 255, 640, 20, hwnd, (HMENU)IDC_STATUS, NULL, NULL);
    if (gStatus && gNormalFont) SendMessageA(gStatus, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    gOutput = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER |
        ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
        20, 285, 640, 260, hwnd, (HMENU)IDC_OUTPUT, NULL, NULL);
    if (gOutput && gNormalFont) SendMessageA(gOutput, WM_SETFONT, (WPARAM)gNormalFont, TRUE);

    setLoggedInState(hwnd, 0);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE:
        initializeUIFonts();
        createMainControls(hwnd);
        break;

    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rect;
        GetClientRect(hwnd, &rect);
        FillRect(hdc, &rect, gBgBrush);
        return 1;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, gBgColor);
        SetTextColor(hdc, gTextColor);
        return (LRESULT)gBgBrush;
    }

    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, RGB(255, 255, 255));
        SetTextColor(hdc, gTextColor);
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_LOGIN:
            handleLogin(hwnd);
            return 0;
        case IDC_RESTOCK:
            handleRestock(hwnd);
            return 0;
        case IDC_SALE:
            handleSale(hwnd);
            return 0;
        case IDC_INVENTORY:
            showInventory();
            return 0;
        case IDC_REPORT:
            if (currentRole != 1) {
                MessageBoxA(hwnd, "Only admin can view the full report.", "Access Denied", MB_OK | MB_ICONWARNING);
            } else {
                showReport();
            }
            return 0;
        case IDC_CHANGE_PASSWORD:
            handleChangePassword(hwnd);
            return 0;
        case IDC_REFRESH:
            refreshSummary();
            showInventory();
            return 0;
        }
        break;

    case WM_CLOSE:
        saveBusinessData(shop, productCount, totalEarnings, totalSpending);
        createBackup(shop, productCount, totalEarnings, totalSpending);
        if (gTitleFont) DeleteObject(gTitleFont);
        if (gLabelFont) DeleteObject(gLabelFont);
        if (gNormalFont) DeleteObject(gNormalFont);
        if (gBgBrush) DeleteObject(gBgBrush);
        if (gPrimaryBrush) DeleteObject(gPrimaryBrush);
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSA wc;
    HWND hwnd;
    MSG msg;

    (void)hPrevInstance;
    (void)lpCmdLine;

    srand((unsigned int)time(NULL));
    loadCredentials();
    loadBusinessData();

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "SNWBusinessManagerWindow";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;

    RegisterClassA(&wc);

    hwnd = CreateWindowA(
        "SNWBusinessManagerWindow",
        "SNW Business Manager",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_SIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 700, 610,
        NULL, NULL, hInstance, NULL
    );

    if (!hwnd) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return (int)msg.wParam;
}
