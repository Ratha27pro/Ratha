#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <cctype>
#include <ctime>
#include <fstream>
#include <sstream>
#include <random>
#include <chrono>
#include <windows.h>
#include <cstdlib>

using namespace std;

struct MenuItem
{
    string name;
    double basePrice;

    MenuItem(const string &itemName, double itemBasePrice)
        : name(itemName), basePrice(itemBasePrice)
    {
    }
};

struct CoffeeOrder
{
    string name;
    string size;
    int quantity;
    double unitPriceUSD;
    double subtotalUSD;
};

bool saveOrderToDatabase(const string &transactionId, const string &customerName,
                         const string &paymentMethod,
                         const vector<CoffeeOrder> &orders, double totalUSD)
{
    const string databaseFile = "cafe_database.txt";
    ifstream existingDatabase(databaseFile);
    bool needsHeader = !existingDatabase.good() || existingDatabase.peek() == ifstream::traits_type::eof();
    existingDatabase.close();

    ofstream database(databaseFile, ios::app);
    if (!database)
        return false;

    if (needsHeader)
    {
        database << "# CAFE DATABASE\n";
        database << "# ORDER|transaction_id|timestamp|payment_method|total_usd\n";
        database << "# CUSTOMER|transaction_id|customer_name\n";
        database << "# ITEM|transaction_id|drink|size|quantity|unit_price_usd|subtotal_usd\n";
    }

    time_t now = time(nullptr);
    tm *local = localtime(&now);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", local);

    database << fixed << setprecision(2);
    database << "ORDER|" << transactionId << "|" << timestamp << "|"
             << paymentMethod << "|" << totalUSD << "\n";
    database << "CUSTOMER|" << transactionId << "|" << customerName << "\n";
    for (size_t i = 0; i < orders.size(); ++i)
    {
        const CoffeeOrder &order = orders[i];
        database << "ITEM|" << transactionId << "|" << order.name << "|"
                 << order.size << "|" << order.quantity << "|"
                 << order.unitPriceUSD << "|" << order.subtotalUSD << "\n";
    }

    return database.good();
}

void showDatabaseOnTerminal()
{
    const string databaseFile = "cafe_database.txt";
    ifstream database(databaseFile);

    cout << "\n================ ALL DATABASE RECORDS ================\n";
    if (!database)
    {
        cout << "No database records found.\n";
        cout << "=======================================================\n";
        return;
    }

    string record;
    while (getline(database, record))
    {
        if (record.rfind("ORDER|", 0) == 0)
        {
            string type, transactionId, date, paymentMethod, total;
            stringstream fields(record);
            getline(fields, type, '|');
            getline(fields, transactionId, '|');
            getline(fields, date, '|');
            getline(fields, paymentMethod, '|');
            getline(fields, total, '|');

            cout << "\nDate: " << date << "\n";
            cout << "Transaction: " << transactionId << "\n";
            cout << "Payment: " << paymentMethod << "\n";
            cout << "Total: $" << total << "\n";
        }
        else if (record.rfind("CUSTOMER|", 0) == 0)
        {
            string type, transactionId, customerName;
            stringstream fields(record);
            getline(fields, type, '|');
            getline(fields, transactionId, '|');
            getline(fields, customerName, '|');
            cout << "Customer name: " << customerName << "\n";
        }
        else if (record.rfind("ITEM|", 0) == 0)
        {
            string type, transactionId, drink, size, quantity, unitPrice, subtotal;
            stringstream fields(record);
            getline(fields, type, '|');
            getline(fields, transactionId, '|');
            getline(fields, drink, '|');
            getline(fields, size, '|');
            getline(fields, quantity, '|');
            getline(fields, unitPrice, '|');
            getline(fields, subtotal, '|');

            cout << "Customer bought: " << drink << " (Size " << size << ")"
                 << ", Quantity: " << quantity << ", Subtotal: $" << subtotal << "\n";
        }
    }

    cout << "=======================================================\n";
}

void clearInputBuffer()
{
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int readIntInRange(const string &prompt, int minValue, int maxValue)
{
    int value;
    while (true)
    {
        cout << prompt;
        cin >> value;

        if (!cin.fail() && value >= minValue && value <= maxValue)
        {
            clearInputBuffer();
            return value;
        }

        clearInputBuffer();
        cout << "Please enter a number between " << minValue << " and " << maxValue << ".\n";
    }
}

string readSize()
{
    string size;
    while (true)
    {
        cout << "Enter the size of coffee (S/M/L): ";
        cin >> size;

        if (size == "S" || size == "s" || size == "M" || size == "m" || size == "L" || size == "l")
            return string(1, static_cast<char>(toupper(static_cast<unsigned char>(size[0]))));

        cout << "Invalid size. Please enter S, M, or L.\n";
    }
}

void printMenu(const vector<MenuItem> &menu)
{
    cout << "===================================\n";
    cout << "Welcome to the coffee AGENCYY\n";
    cout << "===================================\n";
    cout << "    The menu of coffee\n";
    cout << "===================================\n";

    for (size_t i = 0; i < menu.size(); ++i)
    {
        cout << (i + 1) << ". " << menu[i].name << "\n";
    }

    cout << "===================================\n";
}

string generateTransactionId()
{
    time_t now = time(nullptr);
    tm *local = localtime(&now);
    char buffer[32];

    // Format: CA-YYYYMMDDHHMMSS-XXXX (where XXXX is random)
    strftime(buffer, sizeof(buffer), "CA-%Y%m%d%H%M%S", local);
    string transId = buffer;

    // Add random 4-digit suffix
    static random_device seed;
    static mt19937 generator(seed());
    uniform_int_distribution<int> distribution(1000, 9999);
    transId += "-" + to_string(distribution(generator));

    return transId;
}

int main()
{
    const double exchangeRate = 4100.0; // 1 USD = 4100 riel
    vector<MenuItem> menu;
    menu.reserve(100);
    menu.emplace_back("Espresso", 2.00);
    menu.emplace_back("Iced Latte", 1.50);
    menu.emplace_back("Cappuccino", 2.00);
    menu.emplace_back("Iced Americano", 2.50);
    menu.emplace_back("Matcha", 1.50);
    menu.emplace_back("Matcha strawberry", 2.00);
    menu.emplace_back("Macchiato", 1.50);
    menu.emplace_back("Flat White", 2.00);
    menu.emplace_back("Tea Lemon", 2.00);
    menu.emplace_back("Green Tea", 2.00);
    menu.emplace_back("Brown Sugar", 1.50);
    menu.emplace_back("Chai Latte", 1.50);
    menu.emplace_back("Caramel Latte", 2.00);
    menu.emplace_back("Hot Chocolate", 2.00);
    menu.emplace_back("Iced Coffee", 1.50);
    menu.emplace_back("Milk Tea", 1.50);
    menu.emplace_back("Tassimo", 1.50);
    menu.emplace_back("Coconut Milk", 1.00);
    menu.emplace_back("Coconut cream", 1.00);
    menu.emplace_back("Coconut Latte", 1.50);
    menu.emplace_back("Coconut Matcha", 1.50);
    menu.emplace_back("Coconut strawberry", 2.00);
    menu.emplace_back("Passion milk", 1.50);
    menu.emplace_back("Passion soda", 1.00);
    menu.emplace_back("Passion tea", 1.50);
    menu.emplace_back("Passion latte", 1.00);
    menu.emplace_back("Passion cream", 1.50);

    time_t now = time(nullptr);
    tm *local = localtime(&now);
    // Day, month, year
    int day = local->tm_mday;
    int month = local->tm_mon + 1;
    int year = local->tm_year + 1900;
    // Hour, minute
    int hour24 = local->tm_hour;
    int minute = local->tm_min;
    int hour = hour24 % 12;
    if (hour == 0)
        hour = 12;
    string period = (hour24 >= 12 ? "PM" : "AM");

    printMenu(menu);

    string customerName;
    cout << "Customer Name: ";
    getline(cin, customerName);
    string customernumber;
    cout << "Customer Number:(885)";
    getline(cin, customernumber);
    cout << "==============================================\n";

    int orderCount = readIntInRange("How many different drinks would you like to order? ", 1, 27);
    vector<CoffeeOrder> orders;

    for (int i = 0; i < orderCount; ++i)
    {
        cout << "\n orders " << (i + 1) << " of " << orderCount << ":\n";
        int menuNumber = readIntInRange("Choose coffee number: ", 1, static_cast<int>(menu.size()));
        string size = readSize();
        int quantity = readIntInRange("How many quantity of this drink? ", 1, 100);

        double sizeMultiplier = 1.0;
        if (size == "M")
            sizeMultiplier = 1.50; // The price original * 1.50
        else if (size == "L")
            sizeMultiplier = 2.00; // The price original* 2,00

        const MenuItem &selected = menu[static_cast<size_t>(menuNumber - 1)];
        double unitPriceUSD = selected.basePrice * sizeMultiplier;
        double subtotalUSD = unitPriceUSD * quantity;

        orders.push_back({selected.name, size, quantity, unitPriceUSD, subtotalUSD});
    }

    {
        cout << "==============================================\n";
        cout << "==============================================\n";
    }

    // Compute totals before payment so payment logic can use them.
    double totalUSD = 0.0;
    int totalQuantity = 0;
    for (size_t i = 0; i < orders.size(); ++i)
    {
        totalUSD += orders[i].subtotalUSD;
        totalQuantity += orders[i].quantity;
    }
    // Discount 10% for buying 5 or more quantity
    double discountPercent = 0.0;
    if (totalQuantity >= 5)
    {
        discountPercent += 10.0;
        cout << "Buy 5 quantity discount: 10% off\n";
        cout << "===============================================\n";

        cout << "===============================================\n";
    }
    cout << "Total price before discount: $" << fixed << setprecision(2) << totalUSD << "\n";
    cout << "Total discount: " << discountPercent << "%\n";

    double discountUSD = totalUSD * discountPercent / 100.0;
    totalUSD -= discountUSD;

    double totalRiel = totalUSD * exchangeRate;

    cout << fixed << setprecision(2);
    cout << "Discount: " << discountPercent << "% (-$" << discountUSD << ")\n";
    cout << "Total (USD): " << totalUSD << " USD\n";
    cout << "Total (RIEL): " << totalRiel << " Riel\n";
    cout << "==============================================\n";
    cout << "\nPayment Method\n";
    cout << "1. Cash\n";
    cout << "2. Card\n";
    cout << "3. KHQR\n";
    int payment = readIntInRange("Choose: ", 1, 3);
    cout << "==============================================\n";
    if (payment == 1)
    {
        double paidAmount;

        do
        {
            cout << "The total amount is: $" << fixed << setprecision(2) << totalUSD << "\n";
            cout << "Customer pays (USD): ";
            cin >> paidAmount;

            if (paidAmount < totalUSD)
                cout << "Not enough money.\n";

        } while (paidAmount < totalUSD);
        cout << "==============================================\n";
        cout << "Pay back to customer: $" << fixed << setprecision(2)
             << paidAmount - totalUSD << endl;

        cout << "Pay back to customer: " << fixed << setprecision(2)
             << (paidAmount - totalUSD) * exchangeRate
             << " Riel" << endl;
    }
    else if (payment == 2)
    {
        string cardNumber;
        do
        {
            cout << "============ Card payment selected =========\n";
            cout << "Card Number : ";
            getline(cin, cardNumber);
            bool containsOnlyDigits = !cardNumber.empty() && all_of(
                                                                 cardNumber.begin(), cardNumber.end(), [](unsigned char character)
                                                                 { return isdigit(character); });
            if (!containsOnlyDigits)
                cout << "Card number must contain numbers only. Please try again.\n";
        } while (cardNumber.empty() || any_of(
                                           cardNumber.begin(), cardNumber.end(), [](unsigned char character)
                                           { return !isdigit(character); }));

        cout << "Total amount due: $" << fixed << setprecision(2) << totalUSD << "\n";
        cout << "==============================================\n";
        cout << "Processing card payment for $" << fixed << setprecision(2) << totalUSD << "...\n";
        cout << "Payment completed.\n";
        cout << "==============================================\n";
    }
    else
    {
        const string qrFromProject = "assets/QR/QR Payment.jpg";
        const string qrFromOutput = "../assets/QR/QR Payment.jpg";

        string qrCodeFile = qrFromProject;

        ifstream qrCode(qrCodeFile);

        if (!qrCode.good())
        {
            qrCode.close();

            qrCodeFile = qrFromOutput;

            qrCode.open(qrCodeFile);
        }

        cout << "=========== KHQR PAYMENT ==============\n";
        cout << "Merchant: Coffee Agency\n";
        cout << "Bank: KHQR PAYMENT\n";
        cout << "Amount: $" << fixed << setprecision(2)
             << totalUSD << "\n";

        if (qrCode.good())
        {
            qrCode.close();
            cout << "==================================\n";
            cout << "Opening your QR code...\n";

#ifdef _WIN32
            string openCommand =
                "start \"\" \"" + qrCodeFile + "\"";

            system(openCommand.c_str());
#else
            string openCommand =
                "xdg-open \"" + qrCodeFile + "\" >/dev/null 2>&30";

            system(openCommand.c_str());
#endif

            cout << "Scan KHQR to pay...\n";
            cout << "Waiting for customer to finish scanning...\n";
            cout << "==================================\n";

            // Wait 10 seconds
            Sleep(10000);

            // Automatically close QR image
            system("taskkill /IM \"QR Payment.jpg\" /F >nul 2>30");
            cout << "==================================\n";
            cout << "Payment Successful!\n";
            cout << "Continue...\n";
            cout << "==================================\n";
        }

        else
        {
            cout << "QR code image not found.\n";
        }
    }

    string transactionId = generateTransactionId();
    string paymentMethod = payment == 1 ? "Cash" : (payment == 2 ? "Card" : "KHQR");
    if (saveOrderToDatabase(transactionId, customerName, paymentMethod, orders, totalUSD))
    {
        cout << "Order saved to the database successfully.\n";
    }
    else
        cout << "Warning: order could not be saved to the database.\n";

    // Print the receipt last, after payment completed.
    cout << "==============================================\n";
    cout << setw(10) << "Date: " << day << "/" << month << "/" << year << "\n";

    ostringstream timeStream;
    timeStream << setw(2) << setfill('0') << hour << ":"
               << setw(2) << setfill('0') << minute << " " << period;
    cout << setw(10) << "Time: " << timeStream.str() << "\n";

    cout << setw(10) << "Location: " << " Phnom Penh , Cambodia" << "\n";
    cout << setw(10) << "Transaction ID:" << transactionId << "\n";
    cout << setw(10) << "Customer: " << customerName << "\n";
    cout << setw(10) << "Customer Number: " << customernumber << "\n";
    cout << "\n================ Your Receipt ================\n";
    cout << left << setw(4) << "#" << setw(18) << "Drink" << setw(6) << "Size" << setw(10)
         << "quantity" << setw(12) << "Unit(USD)" << setw(14) << "Subtotal(USD)" << setw(14)
         << "Subtotal(real)\n";
    cout << string(70, '-') << "\n";

    for (size_t i = 0; i < orders.size(); ++i)
    {
        const CoffeeOrder &order = orders[i];
        double subtotalRiel = order.subtotalUSD * exchangeRate;

        cout << left << setw(4) << (i + 1)
             << setw(18) << order.name
             << setw(6) << order.size
             << setw(10) << order.quantity
             << setw(12) << fixed << setprecision(2) << order.unitPriceUSD
             << setw(14) << order.subtotalUSD
             << subtotalRiel << "\n";
    }

    cout << string(70, '=') << "\n";
    cout << fixed << setprecision(2);
    cout << "Total (USD): " << totalUSD << " USD\n";
    cout << "Total (REAL): " << totalRiel << " Riel\n";
    cout << "=============================================================\n";
    cout << "The name wifi of coffee Agency is: " << "coffee Agency" << "\n";
    cout << "The password is: " << "********" << "\n";
    cout << "==============================================\n";
    cout << "==============================================\n";
    int runagain = readIntInRange(
        "Do you want to run the program again? (1. Yes, 2. No): ",
        1, 2);

    if (runagain == 1)
    {
        return main(); // Restart the program
    }
    else if (runagain == 2) // End the program
    {
        cout << "Thank you for using the program!\n";
    }
    int showDatabase = readIntInRange(
        "Show database records? (3. Yes, 4. No): ",
        3, 4);

    if (showDatabase == 3)
    {
        showDatabaseOnTerminal();
    }
    else if (showDatabase == 4)
    {
        cout << "Thank you for buying from Coffee Agency!\n";
    }
    cout << "==============================================\n";

    return 0;
}
