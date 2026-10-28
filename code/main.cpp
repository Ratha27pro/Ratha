// Company Management System - no-install database version (C++17)
// Uses only the standard library: two "tables" saved as departments.csv and employees.csv
// Build: g++ -std=c++17 -Wall -Wextra -o company_manager_files company_manager_files.cpp
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

// ---------- Tables ----------
struct Department {
    int id{};
    string name;
};

struct Employee {
    int id{};
    string name;
    int departmentId{};  // points to Department::id (like a foreign key)
    string position;
    double salary{};
};

// ---------- Result rows (employee joined with its department name) ----------
struct EmployeeRow {
    int id{};
    string name;
    string department;
    string position;
    double salary{};
};

struct DepartmentSummary {
    string name;
    int headcount{};
    double totalSalary{};
    double avgSalary{};
};

// ---------- The database ----------
class FileDatabase {
public:
    FileDatabase(string deptFile, string empFile)
        : deptFile_(move(deptFile)), empFile_(move(empFile)) {
        load();
    }

    // Validates input, creates the department if needed, saves immediately.
    int addEmployee(const string& name, const string& dept, const string& position,
                    double salary) {
        if (name.empty()) throw runtime_error("Name cannot be empty.");
        if (salary < 0) throw runtime_error("Salary cannot be negative.");

        Employee e;
        e.id = nextEmployeeId();
        e.name = name;
        e.departmentId = departmentId(dept.empty() ? "General" : dept);
        e.position = position;
        e.salary = salary;
        employees_.push_back(e);
        save();
        return e.id;
    }

    vector<EmployeeRow> listAll() const { return rows(""); }
    vector<EmployeeRow> searchByName(const string& keyword) const { return rows(keyword); }

    bool updateSalary(int id, double salary) {
        if (salary < 0) throw runtime_error("Salary cannot be negative.");
        for (auto& e : employees_) {
            if (e.id == id) {
                e.salary = salary;
                save();
                return true;
            }
        }
        return false;
    }

    bool removeEmployee(int id) {
        auto it = remove_if(employees_.begin(), employees_.end(),
                            [id](const Employee& e) { return e.id == id; });
        if (it == employees_.end()) return false;
        employees_.erase(it, employees_.end());
        save();
        return true;
    }

    vector<DepartmentSummary> salaryByDepartment() const {
        vector<DepartmentSummary> result;
        for (const auto& d : departments_) {
            DepartmentSummary s;
            s.name = d.name;
            for (const auto& e : employees_) {
                if (e.departmentId == d.id) {
                    s.headcount++;
                    s.totalSalary += e.salary;
                }
            }
            s.avgSalary = s.headcount ? s.totalSalary / s.headcount : 0.0;
            result.push_back(s);
        }
        sort(result.begin(), result.end(),
             [](const DepartmentSummary& a, const DepartmentSummary& b) { return a.name < b.name; });
        return result;
    }

private:
    static string toLower(string s) {
        transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return tolower(c); });
        return s;
    }

    static vector<string> split(const string& line) {
        vector<string> parts;
        string part;
        stringstream ss(line);
        while (getline(ss, part, ',')) parts.push_back(part);
        return parts;
    }

    int nextEmployeeId() const {
        int maxId = 0;
        for (const auto& e : employees_) maxId = max(maxId, e.id);
        return maxId + 1;
    }

    // Get the department's ID, creating the department if it doesn't exist yet.
    int departmentId(const string& name) {
        int maxId = 0;
        for (const auto& d : departments_) {
            if (toLower(d.name) == toLower(name)) return d.id;
            maxId = max(maxId, d.id);
        }
        departments_.push_back({maxId + 1, name});
        return maxId + 1;
    }

    string departmentName(int id) const {
        for (const auto& d : departments_)
            if (d.id == id) return d.name;
        return "";
    }

    vector<EmployeeRow> rows(const string& keyword) const {
        vector<EmployeeRow> result;
        const string key = toLower(keyword);
        for (const auto& e : employees_) {
            if (toLower(e.name).find(key) == string::npos) continue;
            result.push_back({e.id, e.name, departmentName(e.departmentId), e.position, e.salary});
        }
        return result;
    }

    void load() {
        ifstream din(deptFile_);
        string line;
        while (getline(din, line)) {
            auto p = split(line);
            if (p.size() < 2) continue;
            try {
                departments_.push_back({stoi(p[0]), p[1]});
            } catch (...) {
            }
        }
        ifstream ein(empFile_);
        while (getline(ein, line)) {
            auto p = split(line);
            if (p.size() < 5) continue;
            try {
                employees_.push_back({stoi(p[0]), p[1], stoi(p[2]), p[3], stod(p[4])});
            } catch (...) {
            }
        }
    }

    void save() const {
        ofstream dout(deptFile_);
        for (const auto& d : departments_) dout << d.id << ',' << d.name << '\n';
        ofstream eout(empFile_);
        for (const auto& e : employees_)
            eout << e.id << ',' << e.name << ',' << e.departmentId << ',' << e.position << ','
                 << e.salary << '\n';
    }

    string deptFile_, empFile_;
    vector<Department> departments_;
    vector<Employee> employees_;
};

// ---------- UI helpers ----------
string prompt(const string& label) {
    cout << label;
    string s;
    getline(cin, s);
    replace(s.begin(), s.end(), ',', ' ');  // commas would break the CSV format
    return s;
}

double promptNumber(const string& label) {
    while (true) {
        try {
            return stod(prompt(label));
        } catch (...) {
            cout << "Please enter a valid number.\n";
        }
    }
}

void printTable(const vector<EmployeeRow>& list) {
    cout << left << setw(5) << "ID" << setw(20) << "Name" << setw(15) << "Department"
         << setw(18) << "Position" << "Salary\n "<< "$"
         << string(70, '-') << '\n';
    for (const auto& e : list)
        cout << left << setw(5) << e.id << setw(20) << e.name << setw(15) << e.department
             << setw(18) << e.position << fixed << setprecision(2) << e.salary << '\n';
}

void printReport(const vector<DepartmentSummary>& rowsList) {
    cout << left << setw(20) << "Department" << setw(12) << "Employees" << setw(15)
         << "Total salary" << "Average\n"
         << string(60, '-') << '\n';
    for (const auto& r : rowsList)
        cout << left << setw(20) << r.name << setw(12) << r.headcount << fixed << setprecision(2)
             << setw(15) << r.totalSalary << r.avgSalary << '\n';
}

// ---------- Application ----------
int main() {
    FileDatabase db("departments.csv", "employees.csv");

    while (true) {
        cout << "\n=== Company Management System ===\n"
                "1. Add employee\n2. List employees\n3. Search by name\n"
                "4. Update salary\n5. Delete employee\n6. Department payroll report\n"
                "0. Exit\n";
        const string choice = prompt("Choose: ");

        try {
            if (choice == "1") {
                string name = prompt("Name: ");
                string dept = prompt("Department: ");
                string pos = prompt("Position: ");
                double salary = promptNumber("Salary: ");
                int newId = db.addEmployee(name, dept, pos, salary);
                cout << "Added with ID " << newId << ".\n";
            } else if (choice == "2") {
                printTable(db.listAll());
            } else if (choice == "3") {
                printTable(db.searchByName(prompt("Name contains: ")));
            } else if (choice == "4") {
                int id = static_cast<int>(promptNumber("Employee ID: "));
                double salary = promptNumber("New salary: ");
                cout << (db.updateSalary(id, salary) ? "Updated.\n" : "Not found.\n");
            } else if (choice == "5") {
                int id = static_cast<int>(promptNumber("Employee ID: "));
                cout << (db.removeEmployee(id) ? "Deleted.\n" : "Not found.\n");
            } else if (choice == "6") {
                printReport(db.salaryByDepartment());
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