// Daily Expense Tracker (riel) - C++17, no libraries to install
// Record what you spend. Date and time are filled in automatically;
// answer "n" when asked to type a different Day + Month + Year + Time (HH:MM).
// Data is saved in expenses.csv (id,month,day,time,amount,note)  where month is "YYYY-MM".
// Older files without a time column still load (their time shows as --:--).
// Build: g++ -std=c++17 -Wall -Wextra -o expense_tracker daily_expense_tracker.cpp
#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

const string NO_TIME = "--:--";  // used for old records that have no time

// ---------- Data ----------
struct Expense {
    int id{};
    string month;        // "YYYY-MM", e.g. "2026-10" (year + month)
    int day{};           // 1..31
    string time;         // "HH:MM" (24-hour), or "--:--" if unknown
    long long amount{};  // in riel
    string note;
};

// ---------- Date and time helpers ----------
string currentMonth() {
    time_t t = time(nullptr);
    tm* lt = localtime(&t);
    char buf[16];
    strftime(buf, sizeof(buf), "%Y-%m", lt);
    return buf;
}

string currentTime() {
    time_t t = time(nullptr);
    tm* lt = localtime(&t);
    char buf[16];
    strftime(buf, sizeof(buf), "%H:%M", lt);
    return buf;
}

int currentDay() {
    time_t t = time(nullptr);
    tm* lt = localtime(&t);
    return lt->tm_mday;
}

bool isValidMonth(const string& s) {
    if (s.size() != 7 || s[4] != '-') return false;
    for (size_t i = 0; i < s.size(); i++)
        if (i != 4 && !isdigit(static_cast<unsigned char>(s[i]))) return false;
    int m = stoi(s.substr(5, 2));
    return m >= 1 && m <= 12;
}

// "9:05" or "09:05" -> "09:05". Returns "" if the text is not a valid 24-hour time.
string normalizeTime(string s) {
    s.erase(remove_if(s.begin(), s.end(), [](unsigned char c) { return isspace(c); }), s.end());
    size_t p = s.find(':');
    if (p == string::npos) return "";
    string h = s.substr(0, p), m = s.substr(p + 1);
    if (h.empty() || h.size() > 2 || m.size() != 2) return "";
    for (char c : h + m)
        if (!isdigit(static_cast<unsigned char>(c))) return "";
    int hh = stoi(h), mm = stoi(m);
    if (hh > 23 || mm > 59) return "";
    ostringstream os;
    os << setfill('0') << setw(2) << hh << ':' << setw(2) << mm;
    return os.str();
}

int daysInMonth(const string& month) {
    int y = stoi(month.substr(0, 4));
    int m = stoi(month.substr(5, 2));
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    return (m == 2 && leap) ? 29 : days[m - 1];
}

string monthName(const string& month) {
    static const char* names[] = {"January", "February", "March",     "April",   "May",      "June",
                                  "July",    "August",   "September", "October", "November", "December"};
    return string(names[stoi(month.substr(5, 2)) - 1]) + " " + month.substr(0, 4);
}

// day 5 + "2026-10" -> "05/10/2026"
string formatDate(int day, const string& month) {
    ostringstream os;
    os << setfill('0') << setw(2) << day << '/' << month.substr(5, 2) << '/' << month.substr(0, 4);
    return os.str();
}

// 1234567 -> "1,234,567 riel"
string formatRiel(long long n) {
    string s = to_string(n);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(i, ",");
    return s + " riel";
}

// ---------- Database (file) ----------
class ExpenseDatabase {
public:
    explicit ExpenseDatabase(string file) : file_(move(file)) { load(); }

    int add(const string& month, int day, const string& time, long long amount,
            const string& note) {
        if (!isValidMonth(month)) throw runtime_error("Month must look like 2026-10.");
        int maxDay = daysInMonth(month);
        if (day < 1 || day > maxDay)
            throw runtime_error(monthName(month) + " has only " + to_string(maxDay) + " days.");
        string t = normalizeTime(time);
        if (t.empty()) throw runtime_error("Time must look like 14:30 (24-hour).");
        if (amount <= 0) throw runtime_error("Amount must be more than 0.");

        Expense e;
        e.id = nextId();
        e.month = month;
        e.day = day;
        e.time = t;
        e.amount = amount;
        e.note = note;
        expenses_.push_back(e);
        save();
        return e.id;
    }

    // Every expense, oldest first
    vector<Expense> all() const { return sorted(expenses_); }

    // All expenses of one month/year, ordered by day then time
    vector<Expense> forMonth(const string& month) const {
        vector<Expense> result;
        for (const auto& e : expenses_)
            if (e.month == month) result.push_back(e);
        return sorted(result);
    }

    vector<Expense> forDay(const string& month, int day) const {
        vector<Expense> result;
        for (const auto& e : forMonth(month))
            if (e.day == day) result.push_back(e);
        return result;
    }

    // Copies the expense with this ID into `out`; false if the ID doesn't exist
    bool find(int id, Expense& out) const {
        for (const auto& e : expenses_) {
            if (e.id == id) {
                out = e;
                return true;
            }
        }
        return false;
    }

    // Change the amount, date and time of an existing expense (same checks as add)
    bool update(int id, const string& month, int day, const string& time, long long amount) {
        if (!isValidMonth(month)) throw runtime_error("Month must look like 2026-10.");
        int maxDay = daysInMonth(month);
        if (day < 1 || day > maxDay)
            throw runtime_error(monthName(month) + " has only " + to_string(maxDay) + " days.");
        string t = (time == NO_TIME) ? NO_TIME : normalizeTime(time);
        if (t.empty()) throw runtime_error("Time must look like 14:30 (24-hour).");
        if (amount <= 0) throw runtime_error("Amount must be more than 0.");

        for (auto& e : expenses_) {
            if (e.id == id) {
                e.month = month;
                e.day = day;
                e.time = t;
                e.amount = amount;
                save();
                return true;
            }
        }
        return false;
    }

    bool remove(int id) {
        auto it = remove_if(expenses_.begin(), expenses_.end(),
                            [id](const Expense& e) { return e.id == id; });
        if (it == expenses_.end()) return false;
        expenses_.erase(it, expenses_.end());
        save();
        return true;
    }

private:
    static vector<Expense> sorted(vector<Expense> list) {
        sort(list.begin(), list.end(), [](const Expense& a, const Expense& b) {
            if (a.month != b.month) return a.month < b.month;  // "YYYY-MM" sorts correctly
            if (a.day != b.day) return a.day < b.day;
            if (a.time != b.time) return a.time < b.time;  // "HH:MM" sorts correctly
            return a.id < b.id;
        });
        return list;
    }

    int nextId() const {
        int maxId = 0;
        for (const auto& e : expenses_) maxId = max(maxId, e.id);
        return maxId + 1;
    }

    // New format: id,month,day,time,amount,note
    // Old format: id,month,day,amount,note   (detected because it has no ':' in 4th field)
    void load() {
        ifstream in(file_);
        string line;
        while (getline(in, line)) {
            stringstream ss(line);
            string id, month, day, f4, time, amount, note;
            if (!getline(ss, id, ',') || !getline(ss, month, ',') || !getline(ss, day, ',') ||
                !getline(ss, f4, ','))
                continue;
            if (f4.find(':') != string::npos) {
                time = f4;
                if (!getline(ss, amount, ',')) continue;
            } else {
                time = NO_TIME;
                amount = f4;
            }
            getline(ss, note);  // note is last, may be empty
            try {
                expenses_.push_back({stoi(id), month, stoi(day), time, stoll(amount), note});
            } catch (...) {
            }
        }
    }

    void save() const {
        ofstream out(file_);
        for (const auto& e : expenses_)
            out << e.id << ',' << e.month << ',' << e.day << ',' << e.time << ',' << e.amount
                << ',' << e.note << '\n';
    }

    string file_;
    vector<Expense> expenses_;
};

// ---------- Input helpers ----------
string prompt(const string& label) {
    cout << label;
    string s;
    getline(cin, s);
    return s;
}

// Accepts "5000", "5,000", "5000riel" ...
long long parseNumber(string s) {
    s.erase(remove_if(s.begin(), s.end(), [](unsigned char c) { return c == ',' || isspace(c); }),
            s.end());
    return stoll(s);
}

long long promptNumber(const string& label) {
    while (true) {
        try {
            return parseNumber(prompt(label));
        } catch (...) {
            cout << "Please enter a valid number.\n";
        }
    }
}

// Pressing Enter without typing gives the default value
long long promptNumberDefault(const string& label, long long defaultValue) {
    while (true) {
        string s = prompt(label);
        if (s.empty()) return defaultValue;
        try {
            return parseNumber(s);
        } catch (...) {
            cout << "Please enter a valid number (or press Enter).\n";
        }
    }
}

// Asks for month and year (Enter = the value in `base`, default: this month) -> "YYYY-MM"
string promptMonthYear(const string& base = currentMonth()) {
    string cur = base;
    int curYear = stoi(cur.substr(0, 4));
    int curMonth = stoi(cur.substr(5, 2));
    int m = static_cast<int>(
        promptNumberDefault("Month (1-12, Enter = " + to_string(curMonth) + "): ", curMonth));
    int y = static_cast<int>(
        promptNumberDefault("Year (Enter = " + to_string(curYear) + "): ", curYear));
    if (m < 1 || m > 12) throw runtime_error("Month must be between 1 and 12.");
    if (y < 2000 || y > 2100) throw runtime_error("Year must be between 2000 and 2100.");
    ostringstream os;
    os << y << '-' << setfill('0') << setw(2) << m;
    return os.str();
}

// Asks for a 24-hour time like 14:30 (Enter = keep the value given in `keep`)
string promptTime(const string& keep) {
    while (true) {
        string s = prompt("Time (HH:MM, Enter = keep " + keep + "): ");
        if (s.empty()) return keep;
        string t = normalizeTime(s);
        if (!t.empty()) return t;
        cout << "Please use the format HH:MM, for example 08:30 or 14:05.\n";
    }
}

// ---------- Output ----------
void printExpenses(const vector<Expense>& list) {
    if (list.empty()) {
        cout << "No expenses found.\n";
        return;
    }
    cout << left << setw(5) << "ID" << setw(13) << "Date" << setw(8) << "Time" << setw(18)
         << "Amount" << "Note\n"
         << string(60, '-') << '\n';
    for (const auto& e : list)
        cout << left << setw(5) << e.id << setw(13) << formatDate(e.day, e.month) << setw(8)
             << e.time << setw(18) << formatRiel(e.amount) << e.note << '\n';
}

// Totals per day + grand total for one month
void printMonthSummary(const string& month, const vector<Expense>& list) {
    cout << "\n===== Spending summary: " << monthName(month) << " =====\n";
    if (list.empty()) {
        cout << "No expenses recorded this month.\n";
        return;
    }

    vector<long long> perDay(32, 0);
    long long total = 0;
    for (const auto& e : list) {
        perDay[e.day] += e.amount;
        total += e.amount;
    }

    int daysWithSpending = 0, topDay = 1;
    for (int d = 1; d <= 31; d++) {
        if (perDay[d] == 0) continue;
        daysWithSpending++;
        if (perDay[d] > perDay[topDay]) topDay = d;
        cout << left << setw(8) << ("Day " + to_string(d)) << right << setw(18)
             << formatRiel(perDay[d]) << '\n';
    }
    cout << left << string(26, '-') << '\n';
    cout << left << setw(8) << "TOTAL" << right << setw(18) << formatRiel(total) << '\n';
    cout << "Days with spending : " << daysWithSpending << '\n';
    cout << "Average per day    : " << formatRiel(total / daysWithSpending) << '\n';
    cout << "Highest spending   : Day " << topDay << " (" << formatRiel(perDay[topDay]) << ")\n";
}

// ---------- Application ----------
int main() {
    ExpenseDatabase db("expenses.csv");

    while (true) {
        cout << "\n=== Daily Expense Tracker ===\n"
                "1. Add spending (date and time automatic, or custom)\n"
                "2. Show all expenses (every month)\n"
                "3. Monthly summary (total per day + grand total)\n"
                "4. Show one day\n"
                "5. Edit an amount\n"
                "6. Delete an expense\n"
                "7. Show all expenses of one month\n"
                "0. Exit\n";
        const string choice = prompt("Choose: ");

        try {
            if (choice == "1") {
                // Day, month, year and time come automatically from the clock.
                // Answer "n" to type a different date/time (useful for older expenses).
                int day = currentDay();
                string month = currentMonth();
                string time = currentTime();
                string answer = prompt("Use current date and time (" + formatDate(day, month) +
                                       " " + time + ")? (Enter = yes, n = no): ");
                if (!answer.empty() && (answer[0] == 'n' || answer[0] == 'N')) {
                    day = static_cast<int>(promptNumber("Day (1-31): "));
                    month = promptMonthYear();
                    time = promptTime(time);
                }
                long long amount = promptNumber("Amount spent (riel): ");
                string note = prompt("Note (e.g. lunch, optional): ");
                replace(note.begin(), note.end(), ',', ' ');  // commas would break the CSV
                int id = db.add(month, day, time, amount, note);
                cout << "Saved: " << formatDate(day, month) << " " << time << " - "
                     << formatRiel(amount) << " (ID " << id << ").\n";
            } else if (choice == "2") {
                printExpenses(db.all());
            } else if (choice == "3") {
                string month = promptMonthYear();
                printMonthSummary(month, db.forMonth(month));
            } else if (choice == "4") {
                int day = static_cast<int>(promptNumber("Day (1-31): "));
                string month = promptMonthYear();
                auto list = db.forDay(month, day);
                printExpenses(list);
                long long total = 0;
                for (const auto& e : list) total += e.amount;
                if (!list.empty())
                    cout << formatDate(day, month) << " total: " << formatRiel(total) << '\n';
            } else if (choice == "5") {
                int id = static_cast<int>(promptNumber("Expense ID: "));
                long long amount = promptNumber("New amount (riel): ");
                cout << (db.updateAmount(id, amount) ? "Updated.\n" : "Not found.\n");
            } else if (choice == "6") {
                int id = static_cast<int>(promptNumber("Expense ID: "));
                cout << (db.remove(id) ? "Deleted.\n" : "Not found.\n");
            } else if (choice == "7") {
                printExpenses(db.forMonth(promptMonthYear()));
            } else if (choice == "0") {
                cout << "Goodbye!\n";
                break;
            } else {
                cout << "Invalid option.\n";
            }
        } catch (const runtime_error& err) {
            cout << "Error: " << err.what() << '\n';
        }
    }
    return 0;
}