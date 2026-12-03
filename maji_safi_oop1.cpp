// ============================================================================
//  MAJI SAFI WATER UTILITY SYSTEM  -  OOP 1 VERSION
//
//  Same features as the full version, written using only OOP 1 ideas:
//    - classes and objects (private data, public functions)
//    - constructors (default and parameterised)
//    - getters and setters (encapsulation)
//    - arrays of objects
//    - simple functions, strings, loops, if/else and switch-like menus
//    - simple file input / output
//
//  NOT used (these come in OOP 2 / later): inheritance, polymorphism,
//  templates, vectors, pointers, operator overloading.
//
//  Classes:
//    Customer      - one customer's account
//    Bill          - works out one bill (tiered tariff + penalty)
//    StaffAccount  - one staff username + password
//    WaterSystem   - holds all customers/staff and runs every menu
//
//  Data files created next to the program:
//    customers.txt, staff.txt, transactions.txt
// ============================================================================

#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <cctype>

using namespace std;

// ----------------------------------------------------------------------------
// Constants
// ----------------------------------------------------------------------------
const int MAX_CUSTOMERS = 500;          // size of the customer array
const int MAX_STAFF     = 20;           // size of the staff array

const char* CUSTOMER_FILE    = "customers.txt";
const char* STAFF_FILE       = "staff.txt";
const char* TRANSACTION_FILE = "transactions.txt";

const string CURRENCY = "$";            // change to "KES" if you like
const string PAYBILL  = "992837";


// ============================================================================
//  HELPER FUNCTIONS (ordinary functions, used by the classes below)
// ============================================================================

// Removes spaces at the start and end of a string
string trim(string s) {
    while (!s.empty() && s[0] == ' ')
        s.erase(0, 1);
    while (!s.empty() && s[s.length() - 1] == ' ')
        s.erase(s.length() - 1, 1);
    return s;
}

string toUpper(string s) {
    for (int i = 0; i < (int)s.length(); i++)
        s[i] = toupper(s[i]);
    return s;
}

string toLower(string s) {
    for (int i = 0; i < (int)s.length(); i++)
        s[i] = tolower(s[i]);
    return s;
}

// True if the string is not empty and has only digits 0-9
bool allDigits(string s) {
    if (s.empty()) return false;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9')
            return false;
    }
    return true;
}

// True if the string looks like a number such as 12 or 12.5
bool isNumber(string s) {
    if (s.empty()) return false;
    int dots = 0;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] == '.') {
            dots++;
            if (dots > 1) return false;
        } else if (s[i] < '0' || s[i] > '9') {
            return false;
        }
    }
    return s != ".";
}

// Reads a whole line from the keyboard (so spaces are allowed)
string readLine(string prompt) {
    string s;
    cout << prompt;
    getline(cin, s);
    if (!cin) {                         // keyboard input closed
        cout << "\nInput closed. Exiting.\n";
        exit(0);
    }
    return trim(s);
}

// Keeps asking until the user types something
string readNonEmpty(string prompt) {
    string s;
    while (true) {
        s = readLine(prompt);
        if (!s.empty()) return s;
        cout << "  [!] This field cannot be empty.\n";
    }
}

// Keeps asking until the user types a number that is at least minValue
double readNumber(string prompt, double minValue) {
    string s;
    double value;
    while (true) {
        s = readLine(prompt);
        if (!isNumber(s)) {
            cout << "  [!] Please enter a valid number.\n";
            continue;
        }
        value = atof(s.c_str());
        if (value < minValue) {
            cout << "  [!] The number is too small.\n";
            continue;
        }
        return value;
    }
}

// Asks a yes/no question. Returns true for yes.
bool askYesNo(string prompt) {
    string answer = toLower(readLine(prompt));
    return (answer == "y" || answer == "yes");
}

// Asks for a new password twice (at least 4 characters)
string readNewPassword(string label) {
    string p1, p2;
    while (true) {
        p1 = readLine(label + " (min 4 characters): ");
        if (p1.length() < 4) {
            cout << "  [!] Password is too short.\n";
            continue;
        }
        p2 = readLine("Confirm password: ");
        if (p1 != p2) {
            cout << "  [!] Passwords do not match.\n";
            continue;
        }
        return p1;
    }
}

// Very simple password scrambling: moves every character 3 places up.
// This stops people reading passwords in the file at a glance, but it is
// NOT real security. Real systems use proper hashing (e.g. bcrypt).
string encode(string text) {
    for (int i = 0; i < (int)text.length(); i++)
        text[i] = text[i] + 3;
    return text;
}

// Turns a number into text with 2 decimal places, e.g. 26 -> "26.00"
string numToText(double value) {
    ostringstream out;
    out << fixed << setprecision(2) << value;
    return out.str();
}

// e.g. "$ 26.00"
string money(double value) {
    return CURRENCY + " " + numToText(value);
}

// A negative balance means the customer has credit
string balanceText(double balance) {
    if (balance >= 0)
        return money(balance);
    return money(-balance) + " (CREDIT)";
}

// Current date and time as text
string getDate() {
    time_t now = time(0);
    string d = ctime(&now);
    d.erase(d.length() - 1, 1);         // remove the newline ctime adds
    return d;
}

// Adds one line to the transaction log file
void logTransaction(string line) {
    ofstream out(TRANSACTION_FILE, ios::app);   // ios::app = add to the end
    out << line << "\n";
}


// ============================================================================
//  CLASS: Customer
//  Stores everything about ONE customer.
// ============================================================================
class Customer {
private:
    string accountNo;
    string name;
    string idNumber;
    string phone;
    string address;
    string meterSerial;
    string dateRegistered;
    string password;            // stored scrambled
    double previousReading;
    double currentReading;
    double arrears;             // amount owed. Negative = customer credit

public:
    // Default constructor (needed so we can make an array of Customers)
    Customer() {
        accountNo = "";
        name = "";
        idNumber = "";
        phone = "";
        address = "";
        meterSerial = "";
        dateRegistered = "";
        password = "";
        previousReading = 0;
        currentReading = 0;
        arrears = 0;
    }

    // Parameterised constructor (used when registering a new customer)
    Customer(string acc, string n, string id, string ph, string addr,
             string meter, double startReading, string plainPassword, string date) {
        accountNo = acc;
        name = n;
        idNumber = id;
        phone = ph;
        address = addr;
        meterSerial = meter;
        previousReading = startReading;
        currentReading = startReading;
        arrears = 0;
        dateRegistered = date;
        password = encode(plainPassword);
    }

    // ----- Getters (read the private data) -----
    string getAccountNo() const { return accountNo; }
    string getName() const { return name; }
    string getIdNumber() const { return idNumber; }
    string getPhone() const { return phone; }
    string getAddress() const { return address; }
    string getMeterSerial() const { return meterSerial; }
    string getDateRegistered() const { return dateRegistered; }
    double getPreviousReading() const { return previousReading; }
    double getCurrentReading() const { return currentReading; }
    double getArrears() const { return arrears; }
    bool hasPassword() const { return password != ""; }

    // ----- Setters (change the private data) -----
    void setPreviousReading(double r) { previousReading = r; }
    void setCurrentReading(double r) { currentReading = r; }
    void setArrears(double a) { arrears = a; }
    void setPassword(string plainPassword) { password = encode(plainPassword); }

    // Checks a typed password against the stored one
    bool checkPassword(string typed) const {
        return hasPassword() && password == encode(typed);
    }

    // Prints this customer's details
    void display() const {
        cout << "\n------------------------------------------------------------\n";
        cout << left << setw(20) << " Account Number:" << accountNo << "\n";
        cout << left << setw(20) << " Name:" << name << "\n";
        cout << left << setw(20) << " National ID:" << idNumber << "\n";
        cout << left << setw(20) << " Phone:" << phone << "\n";
        cout << left << setw(20) << " Address:" << address << "\n";
        cout << left << setw(20) << " Meter Serial:" << meterSerial << "\n";
        cout << left << setw(20) << " Last Reading:" << numToText(currentReading) << " m3\n";
        if (arrears >= 0)
            cout << left << setw(20) << " Balance Due:" << money(arrears) << "\n";
        else
            cout << left << setw(20) << " Account Credit:" << money(-arrears) << "\n";
        cout << left << setw(20) << " Registered:" << dateRegistered << "\n";
        cout << "------------------------------------------------------------\n";
    }

    // Writes this customer to a file, one field per line
    void saveTo(ofstream& out) const {
        out << accountNo << "\n";
        out << name << "\n";
        out << idNumber << "\n";
        out << phone << "\n";
        out << address << "\n";
        out << meterSerial << "\n";
        out << numToText(previousReading) << "\n";
        out << numToText(currentReading) << "\n";
        out << numToText(arrears) << "\n";
        out << dateRegistered << "\n";
        out << password << "\n";
    }

    // Reads one customer from a file. Returns false if there is no more data.
    bool loadFrom(ifstream& in) {
        string line;
        if (!getline(in, accountNo)) return false;
        if (accountNo == "") return false;
        getline(in, name);
        getline(in, idNumber);
        getline(in, phone);
        getline(in, address);
        getline(in, meterSerial);
        getline(in, line);  previousReading = atof(line.c_str());
        getline(in, line);  currentReading = atof(line.c_str());
        getline(in, line);  arrears = atof(line.c_str());
        getline(in, dateRegistered);
        getline(in, password);
        return true;
    }
};


// ============================================================================
//  CLASS: Bill
//  Works out ONE bill using the tiered tariff:
//     Tier 1:  0 - 10 m3   @ 0.80 per m3
//     Tier 2: 11 - 30 m3   @ 1.20 per m3
//     Tier 3:  above 30 m3 @ 1.80 per m3
//  plus a 5% penalty if there are unpaid arrears.
// ============================================================================
class Bill {
private:
    double previousReading;
    double currentReading;
    double consumption;
    double baseCharge;
    double penalty;
    double arrears;
    double totalDue;

public:
    // The constructor does the whole calculation
    Bill(double prev, double curr, double oldArrears) {
        previousReading = prev;
        currentReading = curr;
        consumption = curr - prev;
        arrears = oldArrears;

        if (consumption <= 10) {
            baseCharge = consumption * 0.80;
        } else if (consumption <= 30) {
            baseCharge = (10 * 0.80) + ((consumption - 10) * 1.20);
        } else {
            baseCharge = (10 * 0.80) + (20 * 1.20) + ((consumption - 30) * 1.80);
        }

        // 5% late payment penalty, only if the customer owes money
        if (arrears > 0)
            penalty = arrears * 0.05;
        else
            penalty = 0;

        totalDue = baseCharge + arrears + penalty;
    }

    double getConsumption() const { return consumption; }
    double getTotalDue() const { return totalDue; }

    // Prints the billing statement for a customer
    void print(const Customer& c) const {
        cout << "\n============================================================\n";
        cout << "           MAJI SAFI WATER UTILITY - BILLING STATEMENT      \n";
        cout << "============================================================\n";
        cout << left << setw(20) << "Customer Name:" << c.getName() << "\n";
        cout << left << setw(20) << "Account Number:" << c.getAccountNo() << "\n";
        cout << left << setw(20) << "Meter Serial No:" << c.getMeterSerial() << "\n";
        cout << left << setw(20) << "Address:" << c.getAddress() << "\n";
        cout << left << setw(20) << "Date:" << getDate() << "\n";
        cout << "------------------------------------------------------------\n";
        cout << left << setw(25) << "Previous Reading:" << numToText(previousReading) << " m3\n";
        cout << left << setw(25) << "Current Reading:" << numToText(currentReading) << " m3\n";
        cout << left << setw(25) << "Total Consumption:" << numToText(consumption) << " m3\n";
        cout << "------------------------------------------------------------\n";
        cout << left << setw(35) << "Water Consumption Base Charge:" << CURRENCY << " " << right << setw(9) << numToText(baseCharge) << "\n";
        cout << left << setw(35) << "Previous Outstanding Arrears:" << CURRENCY << " " << right << setw(9) << numToText(arrears) << "\n";
        cout << left << setw(35) << "Late Payment Penalty (5%):" << CURRENCY << " " << right << setw(9) << numToText(penalty) << "\n";
        cout << "------------------------------------------------------------\n";
        cout << left << setw(35) << "TOTAL AMOUNT DUE:" << CURRENCY << " " << right << setw(9) << numToText(totalDue) << "\n";
        cout << left;
        cout << "============================================================\n";
        cout << " SMS Alert Sent To: " << c.getPhone() << "\n";
        cout << " Pay via M-Pesa Paybill: " << PAYBILL << " | Account: " << c.getAccountNo() << "\n";
        cout << "============================================================\n\n";
    }
};


// ============================================================================
//  CLASS: StaffAccount
//  One staff username and password.
// ============================================================================
class StaffAccount {
private:
    string username;
    string password;            // stored scrambled

public:
    StaffAccount() {
        username = "";
        password = "";
    }

    StaffAccount(string user, string plainPassword) {
        username = user;
        password = encode(plainPassword);
    }

    string getUsername() const { return username; }

    bool checkLogin(string user, string typedPassword) const {
        return toLower(username) == toLower(user) && password == encode(typedPassword);
    }

    void saveTo(ofstream& out) const {
        out << username << "\n";
        out << password << "\n";
    }

    bool loadFrom(ifstream& in) {
        if (!getline(in, username)) return false;
        if (username == "") return false;
        getline(in, password);
        return true;
    }
};


// ============================================================================
//  CLASS: WaterSystem
//  Holds ALL the customers and staff (in arrays of objects) and has a
//  function for every job the program does.
// ============================================================================
class WaterSystem {
private:
    Customer customers[MAX_CUSTOMERS];      // array of Customer objects
    int customerCount;                      // how many are really stored
    StaffAccount staff[MAX_STAFF];          // array of StaffAccount objects
    int staffCount;

    // ---------- file handling ----------
    void loadCustomers() {
        customerCount = 0;
        ifstream in(CUSTOMER_FILE);
        if (!in) return;                    // no file yet (first run)
        while (customerCount < MAX_CUSTOMERS && customers[customerCount].loadFrom(in))
            customerCount++;
    }

    void saveCustomers() {
        ofstream out(CUSTOMER_FILE);        // rewrites the whole file
        for (int i = 0; i < customerCount; i++)
            customers[i].saveTo(out);
    }

    void loadStaff() {
        staffCount = 0;
        ifstream in(STAFF_FILE);
        if (!in) return;
        while (staffCount < MAX_STAFF && staff[staffCount].loadFrom(in))
            staffCount++;
    }

    void saveStaff() {
        ofstream out(STAFF_FILE);
        for (int i = 0; i < staffCount; i++)
            staff[i].saveTo(out);
    }

    // ---------- searching ----------
    // Returns the position of the customer in the array, or -1 if not found
    int findCustomer(string accountNo) {
        accountNo = toUpper(accountNo);
        for (int i = 0; i < customerCount; i++) {
            if (toUpper(customers[i].getAccountNo()) == accountNo)
                return i;
        }
        return -1;
    }

    bool idExists(string id) {
        for (int i = 0; i < customerCount; i++) {
            if (customers[i].getIdNumber() == id)
                return true;
        }
        return false;
    }

    bool meterExists(string meter) {
        for (int i = 0; i < customerCount; i++) {
            if (toUpper(customers[i].getMeterSerial()) == toUpper(meter))
                return true;
        }
        return false;
    }

    bool staffNameExists(string user) {
        for (int i = 0; i < staffCount; i++) {
            if (toLower(staff[i].getUsername()) == toLower(user))
                return true;
        }
        return false;
    }

    // ---------- account numbers ----------
    // Customers are never deleted, so the next number is just count + 1.
    // 1 -> MS-000001, 2 -> MS-000002, ...
    string makeAccountNumber() {
        ostringstream out;
        out << "MS-" << setw(6) << setfill('0') << (customerCount + 1);
        return out.str();
    }

    // ---------- history ----------
    // Every log line starts with the account number, so we print the
    // lines that start with the account we want.
    void showHistory(string accountNo) {
        ifstream in(TRANSACTION_FILE);
        cout << "\n------------------ TRANSACTION HISTORY: " << accountNo << " ------------------\n";
        if (!in) {
            cout << " No transactions recorded yet.\n";
            return;
        }
        string line;
        int count = 0;
        while (getline(in, line)) {
            if (line.length() > accountNo.length() &&
                line.substr(0, accountNo.length()) == accountNo &&
                line[accountNo.length()] == ' ') {
                cout << " " << line << "\n";
                count++;
            }
        }
        if (count == 0)
            cout << " No transactions recorded for this account.\n";
        cout << "------------------------------------------------------------------\n";
    }

public:
    // Constructor: loads saved data when the program starts
    WaterSystem() {
        customerCount = 0;
        staffCount = 0;
        loadCustomers();
        loadStaff();
    }

    bool hasStaff() const { return staffCount > 0; }

    // ======================================================================
    //  STAFF ACCOUNTS
    // ======================================================================
    void createStaffAccount() {
        if (staffCount >= MAX_STAFF) {
            cout << "[!] Maximum number of staff accounts reached.\n";
            return;
        }
        string user;
        while (true) {
            user = readNonEmpty("New staff username: ");
            if (user.find(' ') != string::npos)
                cout << "  [!] Username cannot contain spaces.\n";
            else if (staffNameExists(user))
                cout << "  [!] That username is already taken.\n";
            else
                break;
        }
        string pw = readNewPassword("Password");
        staff[staffCount] = StaffAccount(user, pw);
        staffCount++;
        saveStaff();
        cout << "Staff account '" << user << "' created.\n";
    }

    bool staffLogin() {
        cout << "\n--------------------- STAFF LOGIN ---------------------\n";
        for (int attempt = 1; attempt <= 3; attempt++) {
            string u = readLine("Username: ");
            string p = readLine("Password: ");
            for (int i = 0; i < staffCount; i++) {
                if (staff[i].checkLogin(u, p)) {
                    cout << "Login successful. Welcome, " << staff[i].getUsername() << ".\n";
                    return true;
                }
            }
            cout << "[!] Invalid credentials (" << attempt << "/3).\n";
        }
        return false;
    }

    // ======================================================================
    //  CUSTOMER REGISTRATION (assigns the account number)
    //  selfService = true  -> the customer is registering themselves
    //  selfService = false -> a staff member is registering the customer
    // ======================================================================
    void registerCustomer(bool selfService) {
        if (customerCount >= MAX_CUSTOMERS) {
            cout << "[!] The system is full. Cannot add more customers.\n";
            return;
        }

        cout << "\n=============== REGISTER NEW CUSTOMER ===============\n";
        if (selfService)
            cout << "Fill in your details. You will receive your account number at the end.\n";

        string name = readNonEmpty("Full Name: ");

        string id;
        while (true) {
            id = readNonEmpty("National ID Number: ");
            if (!allDigits(id) || id.length() < 6 || id.length() > 9)
                cout << "  [!] ID must be 6-9 digits.\n";
            else if (idExists(id))
                cout << "  [!] A customer with this ID is already registered.\n";
            else
                break;
        }

        string phone;
        while (true) {
            phone = readNonEmpty("Phone Number (e.g. 0712345678): ");
            if (phone.length() == 10 && allDigits(phone) && phone[0] == '0')
                break;
            cout << "  [!] Enter a 10-digit number starting with 0.\n";
        }

        string address = readNonEmpty("Address / Zone / Plot No: ");

        string meter;
        while (true) {
            meter = toUpper(readNonEmpty("Meter Serial Number: "));
            if (meterExists(meter))
                cout << "  [!] This meter is already assigned to another account.\n";
            else
                break;
        }

        double reading = readNumber("Initial Meter Reading (m3): ", 0);

        string password;
        if (selfService)
            password = readNewPassword("Create a password");
        else
            password = readNewPassword("Set a password for the customer");

        // Assign the account number and create the Customer object
        string accountNo = makeAccountNumber();
        customers[customerCount] = Customer(accountNo, name, id, phone, address,
                                            meter, reading, password, getDate());
        customerCount++;
        saveCustomers();

        cout << "\n------------------------------------------------------------\n";
        cout << " REGISTRATION SUCCESSFUL\n";
        cout << "------------------------------------------------------------\n";
        cout << left << setw(20) << " Account Number:" << accountNo << "\n";
        cout << left << setw(20) << " Name:" << name << "\n";
        cout << left << setw(20) << " Phone:" << phone << "\n";
        cout << left << setw(20) << " Meter Serial:" << meter << "\n";
        cout << left << setw(20) << " Address:" << address << "\n";
        cout << " Pay via M-Pesa Paybill " << PAYBILL << ", Account: " << accountNo << "\n";
        cout << " Log in from the main screen with your account number and password.\n";
        cout << "------------------------------------------------------------\n";
    }

    // ======================================================================
    //  METER READING + BILLING
    // ======================================================================
    void recordReadingAndBill() {
        cout << "\n=============== METER READING & BILLING ===============\n";
        int pos = findCustomer(readLine("Account Number: "));
        if (pos == -1) {
            cout << "[!] Account not found.\n";
            return;
        }

        cout << "Customer: " << customers[pos].getName()
             << " | Meter: " << customers[pos].getMeterSerial() << "\n";
        cout << "Previous Reading: " << numToText(customers[pos].getPreviousReading()) << " m3\n";

        double current;
        while (true) {
            current = readNumber("Enter Current Meter Reading (m3): ", 0);
            if (current < customers[pos].getPreviousReading())
                cout << "[ERROR] Current reading cannot be less than the previous reading.\n";
            else
                break;
        }

        // Create a Bill object (its constructor does the calculation)
        Bill bill(customers[pos].getPreviousReading(), current, customers[pos].getArrears());
        bill.print(customers[pos]);

        logTransaction(customers[pos].getAccountNo() + " | " + getDate() +
                       " | BILL | used " + numToText(bill.getConsumption()) +
                       " m3 | total due " + money(bill.getTotalDue()));

        // Update the customer: the total due becomes the new amount owed
        customers[pos].setPreviousReading(current);
        customers[pos].setCurrentReading(current);
        customers[pos].setArrears(bill.getTotalDue());
        saveCustomers();
    }

    // ======================================================================
    //  PAYMENTS
    // ======================================================================
    void recordPayment() {
        cout << "\n=============== RECORD PAYMENT ===============\n";
        int pos = findCustomer(readLine("Account Number: "));
        if (pos == -1) {
            cout << "[!] Account not found.\n";
            return;
        }

        double before = customers[pos].getArrears();
        cout << "Customer: " << customers[pos].getName() << "\n";
        if (before >= 0)
            cout << "Outstanding Balance: " << money(before) << "\n";
        else
            cout << "Account Credit: " << money(-before) << "\n";

        // Warn if there is nothing to pay
        if (before <= 0) {
            cout << "\n[!] This account has NO outstanding bill. Generate a bill first (staff menu option 2).\n";
            cout << "    A payment now would be stored as account CREDIT.\n";
            if (!askYesNo("Continue anyway? (y/n): ")) {
                cout << "Payment cancelled.\n";
                return;
            }
        }

        double amount = readNumber("Amount Paid: ", 0.01);

        // Warn if the payment is bigger than the balance
        if (before > 0 && amount > before) {
            cout << "\n[!] This is " << money(amount - before) << " MORE than the balance due.\n";
            cout << "    The extra will be stored as account CREDIT.\n";
            if (!askYesNo("Continue? (y/n): ")) {
                cout << "Payment cancelled.\n";
                return;
            }
        }

        cout << "Payment Method: 1) M-Pesa  2) Cash  3) Bank\n";
        string method = "";
        string ref = "";
        while (method == "") {
            string choice = readLine("Choice: ");
            if (choice == "1") {
                method = "M-Pesa";
                ref = toUpper(readNonEmpty("M-Pesa Transaction Code: "));
            } else if (choice == "2") {
                method = "Cash";
            } else if (choice == "3") {
                method = "Bank";
                ref = readNonEmpty("Bank Reference: ");
            } else {
                cout << "  [!] Choose 1, 2 or 3.\n";
            }
        }

        // Subtract the payment from the amount owed
        double after = before - amount;
        customers[pos].setArrears(after);
        saveCustomers();

        string refText = "";
        if (ref != "")
            refText = " (ref " + ref + ")";
        logTransaction(customers[pos].getAccountNo() + " | " + getDate() +
                       " | PAYMENT | " + money(amount) + " via " + method + refText +
                       " | balance " + balanceText(after));

        cout << "\n------------------------------------------------------------\n";
        cout << "                  PAYMENT RECEIPT\n";
        cout << "------------------------------------------------------------\n";
        cout << left << setw(20) << " Date:" << getDate() << "\n";
        cout << left << setw(20) << " Account:" << customers[pos].getAccountNo() << "\n";
        cout << left << setw(20) << " Customer:" << customers[pos].getName() << "\n";
        cout << left << setw(20) << " Balance Before:" << balanceText(before) << "\n";
        cout << left << setw(20) << " Amount Paid:" << money(amount) << "\n";
        cout << left << setw(20) << " Method:" << method << refText << "\n";
        cout << left << setw(20) << " Balance Now:" << balanceText(after) << "\n";
        cout << "------------------------------------------------------------\n";
    }

    // ======================================================================
    //  LOOKUP, SEARCH, LIST
    // ======================================================================
    void viewAccount() {
        int pos = findCustomer(readLine("\nAccount Number: "));
        if (pos == -1) {
            cout << "[!] Account not found.\n";
            return;
        }
        customers[pos].display();
        if (askYesNo("Show transaction history? (y/n): "))
            showHistory(customers[pos].getAccountNo());
    }

    void searchByName() {
        string part = toLower(readNonEmpty("\nEnter name (or part of it): "));
        int found = 0;
        cout << "\n" << left << setw(12) << "ACCOUNT" << setw(28) << "NAME"
             << setw(16) << "PHONE" << "BALANCE\n";
        for (int i = 0; i < customerCount; i++) {
            if (toLower(customers[i].getName()).find(part) != string::npos) {
                cout << left << setw(12) << customers[i].getAccountNo()
                     << setw(28) << customers[i].getName()
                     << setw(16) << customers[i].getPhone()
                     << balanceText(customers[i].getArrears()) << "\n";
                found++;
            }
        }
        if (found == 0)
            cout << " No matching customers.\n";
    }

    void listCustomers() {
        cout << "\n=============== ALL CUSTOMERS (" << customerCount << ") ===============\n";
        if (customerCount == 0) {
            cout << " No customers registered yet.\n";
            return;
        }
        cout << left << setw(12) << "ACCOUNT" << setw(28) << "NAME"
             << setw(16) << "METER" << "BALANCE\n";
        double totalOutstanding = 0;
        for (int i = 0; i < customerCount; i++) {
            cout << left << setw(12) << customers[i].getAccountNo()
                 << setw(28) << customers[i].getName()
                 << setw(16) << customers[i].getMeterSerial()
                 << balanceText(customers[i].getArrears()) << "\n";
            if (customers[i].getArrears() > 0)
                totalOutstanding = totalOutstanding + customers[i].getArrears();
        }
        cout << "------------------------------------------------------------\n";
        cout << " Total outstanding arrears: " << money(totalOutstanding) << "\n";
    }

    void resetCustomerPassword() {
        int pos = findCustomer(readLine("\nAccount Number: "));
        if (pos == -1) {
            cout << "[!] Account not found.\n";
            return;
        }
        cout << "Customer: " << customers[pos].getName() << "\n";
        customers[pos].setPassword(readNewPassword("New password"));
        saveCustomers();
        cout << "Password updated for " << customers[pos].getAccountNo() << ".\n";
    }

    // ======================================================================
    //  CUSTOMER PORTAL
    // ======================================================================
    // Returns the customer's position in the array, or -1 if login fails
    int customerLogin() {
        cout << "\n------------------- CUSTOMER LOGIN -------------------\n";
        for (int attempt = 1; attempt <= 3; attempt++) {
            string acc = readLine("Account Number (e.g. MS-000001): ");
            string pw = readLine("Password: ");
            int pos = findCustomer(acc);
            if (pos != -1 && customers[pos].checkPassword(pw)) {
                cout << "Login successful. Welcome, " << customers[pos].getName() << ".\n";
                return pos;
            }
            cout << "[!] Invalid account number or password (" << attempt << "/3).\n";
            if (pos != -1 && !customers[pos].hasPassword())
                cout << "    This account has no password yet. Ask the water office to set one.\n";
        }
        return -1;
    }

    void customerMenu(int pos) {
        string choice;
        do {
            cout << "\n================= MY ACCOUNT (" << customers[pos].getAccountNo() << ") =================\n";
            cout << " 1. View My Account Details\n";
            cout << " 2. My Balance & How to Pay\n";
            cout << " 3. My Transaction History\n";
            cout << " 4. Change Password\n";
            cout << " 0. Logout\n";
            cout << "===================================================\n";
            choice = readLine("Select option: ");

            if (choice == "1") {
                customers[pos].display();
            } else if (choice == "2") {
                cout << "\n------------------------------------------------------------\n";
                if (customers[pos].getArrears() >= 0)
                    cout << " Amount Due: " << money(customers[pos].getArrears()) << "\n";
                else
                    cout << " Account Credit: " << money(-customers[pos].getArrears()) << "\n";
                cout << " Pay via M-Pesa Paybill: " << PAYBILL << " | Account: "
                     << customers[pos].getAccountNo() << "\n";
                cout << "------------------------------------------------------------\n";
            } else if (choice == "3") {
                showHistory(customers[pos].getAccountNo());
            } else if (choice == "4") {
                string old = readLine("Current password: ");
                if (!customers[pos].checkPassword(old)) {
                    cout << "[!] Incorrect password.\n";
                } else {
                    customers[pos].setPassword(readNewPassword("New password"));
                    saveCustomers();
                    cout << "Password changed.\n";
                }
            } else if (choice == "0") {
                cout << "Logged out.\n";
            } else {
                cout << "[!] Invalid option. Try again.\n";
            }
        } while (choice != "0");
    }

    // ======================================================================
    //  STAFF MENU
    // ======================================================================
    void staffMenu() {
        string choice;
        do {
            cout << "\n================== STAFF MENU ====================\n";
            cout << " 1. Register New Customer (assign account number)\n";
            cout << " 2. Record Meter Reading & Generate Bill\n";
            cout << " 3. Record Payment\n";
            cout << " 4. View Customer Account / History\n";
            cout << " 5. Search Customer by Name\n";
            cout << " 6. List All Customers\n";
            cout << " 7. Reset a Customer's Password\n";
            cout << " 8. Create Another Staff Account\n";
            cout << " 0. Logout\n";
            cout << "===================================================\n";
            choice = readLine("Select option: ");

            if (choice == "1")      registerCustomer(false);
            else if (choice == "2") recordReadingAndBill();
            else if (choice == "3") recordPayment();
            else if (choice == "4") viewAccount();
            else if (choice == "5") searchByName();
            else if (choice == "6") listCustomers();
            else if (choice == "7") resetCustomerPassword();
            else if (choice == "8") createStaffAccount();
            else if (choice == "0") cout << "Logged out.\n";
            else                    cout << "[!] Invalid option. Try again.\n";
        } while (choice != "0");
    }

    // ======================================================================
    //  WELCOME SCREEN (runs the whole program)
    // ======================================================================
    void run() {
        cout << "------------------------------------------------------------\n";
        cout << "        MAJI SAFI WATER UTILITY SYSTEM (OOP 1 VERSION)       \n";
        cout << "------------------------------------------------------------\n";

        // First run: no staff account yet, so create the first one
        if (!hasStaff()) {
            cout << "\nFIRST-TIME SETUP: no staff account found.\n";
            cout << "Create the first staff (admin) account now.\n";
            createStaffAccount();
        }

        string choice;
        do {
            cout << "\n==================== WELCOME ======================\n";
            cout << " 1. Staff Login\n";
            cout << " 2. Customer Login\n";
            cout << " 3. Register as a New Customer\n";
            cout << " 0. Exit\n";
            cout << "===================================================\n";
            choice = readLine("Select option: ");

            if (choice == "1") {
                if (staffLogin())
                    staffMenu();
                else
                    cout << "Too many failed attempts.\n";
            } else if (choice == "2") {
                int pos = customerLogin();
                if (pos != -1)
                    customerMenu(pos);
                else
                    cout << "Too many failed attempts.\n";
            } else if (choice == "3") {
                registerCustomer(true);
            } else if (choice == "0") {
                cout << "Data saved. Goodbye.\n";
            } else {
                cout << "[!] Invalid option. Try again.\n";
            }
        } while (choice != "0");
    }
};


// ============================================================================
//  MAIN
// ============================================================================
int main() {
    WaterSystem app;         // creating the object loads the saved data
    app.run();                  // show the menus
    return 0;
}
