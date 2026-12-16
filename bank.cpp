// Banking Management System - compile:  g++ -std=c++17 bank.cpp -o bank
#include <iostream>
#include <string>
#include <ctime>
#include <fstream>
#include <sstream>
using namespace std;

// ==================== Account ====================
// Data shared by every user. The AVL tree stores User pointers.
struct User {
    int id = 0;
    string name, pin;
    virtual ~User() {}
};

struct Admin : User {};

struct Account : User {
    string dob, type;
    int balance = 0;
    bool active = true;
};

// ==================== AVLTree ====================
// Self-balancing search tree ordered by item->id. The tree owns the items.
class AVLTree {
    struct Node {
        User *item;
        Node *left = nullptr, *right = nullptr;
        int height = 1;
    };
    Node *root = nullptr;
    int count = 0;

    static int height(Node *n) { return n ? n->height : 0; }
    static void update(Node *n) {
        int l = height(n->left), r = height(n->right);
        n->height = 1 + (l > r ? l : r);
    }
    static int balanceFactor(Node *n) { return height(n->left) - height(n->right); }
    Node *rightRotate(Node *y) {
        Node *x = y->left;
        y->left = x->right;
        x->right = y;
        update(y);
        update(x);
        return x;
    }
    Node *leftRotate(Node *x) {
        Node *y = x->right;
        x->right = y->left;
        y->left = x;
        update(x);
        update(y);
        return y;
    }
    Node *rebalance(Node *n) {
        update(n);
        if (balanceFactor(n) > 1) {
            if (balanceFactor(n->left) < 0) n->left = leftRotate(n->left);      // LR
            return rightRotate(n);                                             // LL
        }
        if (balanceFactor(n) < -1) {
            if (balanceFactor(n->right) > 0) n->right = rightRotate(n->right);  // RL
            return leftRotate(n);                                              // RR
        }
        return n;
    }
    Node *insert(Node *n, User *item) {
        if (!n) {
            count++;
            return new Node{item};
        }
        if (item->id < n->item->id) n->left = insert(n->left, item);
        else n->right = insert(n->right, item);
        return rebalance(n);
    }
    // Copies the users into an array in ID order
    void inorder(Node *n, User *list[], int &i) {
        if (!n) return;
        inorder(n->left, list, i);
        list[i++] = n->item;
        inorder(n->right, list, i);
    }

public:
    void insert(User *item) { root = insert(root, item); }
    User *search(int id) {
        Node *n = root;
        while (n && n->item->id != id) n = id < n->item->id ? n->left : n->right;
        return n ? n->item : nullptr;
    }
    User **getAll() {                        // caller must delete[] the array
        User **list = new User*[count];
        int i = 0;
        inorder(root, list, i);
        return list;
    }
    int size() const { return count; }
    int treeHeight() const { return height(root); }
};

// ==================== Database ====================
AVLTree accounts;
AVLTree admins;

Account *findAccount(int id) { return static_cast<Account*>(accounts.search(id)); }
Admin *findAdmin(int id) { return static_cast<Admin*>(admins.search(id)); }

// ==================== Utils ====================
struct InputClosed {};          // thrown when input ends
const int LIMIT = 100000000;

// ---------- Input helpers ----------
string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) throw InputClosed();
    return s;
}
long long readNumber(const string& prompt, long long lo, long long hi) {
    while (true) {
        string s = readLine(prompt);
        if (!s.empty() && s.size() <= 10 && s.find_first_not_of("0123456789") == string::npos) {
            long long v = stoll(s);
            if (v >= lo && v <= hi) return v;
        }
        cout << "  Enter a whole number from " << lo << " to " << hi << ".\n";
    }
}
string readPin() {
    while (true) {
        string p = readLine("4-digit PIN: ");
        if (p.size() == 4 && p.find_first_not_of("0123456789") == string::npos) return p;
        cout << "  PIN must be exactly 4 digits.\n";
    }
}
string now() {
    time_t t = time(nullptr);
    char b[20];
    strftime(b, sizeof b, "%Y-%m-%d %H:%M", localtime(&t));
    return b;
}
int ageFrom(const string& dob) {                 // dob = YYYY-MM-DD
    string today = now();
    int age = stoi(today.substr(0, 4)) - stoi(dob.substr(0, 4));
    if (today.substr(5, 5) < dob.substr(5, 5)) age--;
    return age;
}
bool validDate(const string& d) {
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (int i = 0; i < 10; i++)
        if (i != 4 && i != 7 && (d[i] < '0' || d[i] > '9')) return false;
    int y = stoi(d.substr(0, 4)), m = stoi(d.substr(5, 2)), day = stoi(d.substr(8, 2));
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) days[1] = 29;
    return y >= 1900 && m >= 1 && m <= 12 && day >= 1 && day <= days[m - 1];
}

// ==================== FileHandler ====================
const char *const DATA_FILE = "bank_data.txt";

bool loadData() {
    ifstream in(DATA_FILE);
    if (!in) return false;
    string line;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        string f[8], part;
        stringstream ss(line);
        for (int n = 0; n < 8 && getline(ss, part, '|'); n++) f[n] = part;
        try {
            if (f[0] == "D") {
                Admin *d = new Admin;
                d->id = stoi(f[1]); d->name = f[2]; d->pin = f[3];
                admins.insert(d);
            } else if (f[0] == "A") {
                Account *a = new Account;
                a->id = stoi(f[1]); a->name = f[2]; a->dob = f[3]; a->type = f[4];
                a->balance = stoi(f[5]); a->active = f[6] == "1"; a->pin = f[7];
                accounts.insert(a);
            }
        } catch (...) {
            cout << "Bad line in data file: " << line << '\n';
            return false;
        }
    }
    return true;
}

// ==================== Operations ====================
void showAccount(const Account& a) {
    cout << "\n  ID: " << a.id << "   Name: " << a.name << "\n  Type: " << a.type
         << "   Status: " << (a.active ? "Active" : "Inactive") << "\n  DOB: " << a.dob
         << "   Age: " << ageFrom(a.dob) << "\n  Balance: Rs " << a.balance << '\n';
}
// ==================== AdminMenu ====================
void adminMenu() {
    while (true) {
        int c = readNumber("\n--- Admin ---\n3. Search account  0. Logout\nChoice: ", 0, 3);
        if (c == 0) return;
        if (c != 3) continue;
        Account *a = findAccount(readNumber("Account ID: ", 1, 999999999));
        if (a) showAccount(*a);
        else cout << "  Account not found.\n";
    }
}

// ==================== HolderMenu ====================
void holderMenu(int id) {
    while (true) {
        Account *a = findAccount(id);
        cout << "\n--- " << a->name << " ---\n";
        int c = readNumber("1. Details  0. Logout\nChoice: ", 0, 1);
        if (c == 0) return;
        if (c == 1) showAccount(*a);
    }
}

// ==================== main ====================
void login(bool isAdmin) {
    int id = readNumber("ID: ", 1, 999999999);
    Admin *ad = isAdmin ? findAdmin(id) : nullptr;
    Account *ac = isAdmin ? nullptr : findAccount(id);
    if (!ad && !ac) { cout << "  ID not found.\n"; return; }
    if (ac && !ac->active) { cout << "  Account inactive. Contact the bank.\n"; return; }
    for (int tries = 3; tries > 0; tries--) {
        if (readLine("PIN: ") == (ad ? ad->pin : ac->pin)) {
            if (isAdmin) adminMenu();
            else holderMenu(id);
            return;
        }
        cout << "  Wrong PIN. Tries left: " << tries - 1 << '\n';
    }
}

int main() {
    if (!loadData()) {
        cout << "Cannot load " << DATA_FILE << ". Run the program from its folder.\n";
        return 1;
    }
    try {
        while (true) {
            cout << "\n===== BANK =====\n1. Admin login  2. Account holder login  0. Exit\n";
            int c = readNumber("Choice: ", 0, 2);
            if (c == 0) return 0;
            login(c == 1);
        }
    } catch (InputClosed&) {
        return 0;
    }
}
