// Banking Management System - compile:  g++ -std=c++17 bank.cpp -o bank
#include <iostream>
#include <string>
#include <ctime>
#include <fstream>
#include <sstream>
using namespace std;

// ==================== Transaction ====================
// One record = one node of a doubly linked list. ID 0 means cash.
class Transaction
{
public:
    int transaction_id, sender, reciever, amount;
    string date; // "YYYY-MM-DD HH:MM"
    Transaction *next = nullptr, *previous = nullptr;
    static inline int Count = 0; // last transaction ID used

    Transaction(int sender, int reciever, int amount, string date)
        : sender(sender), reciever(reciever), amount(amount), date(date)
    {
        transaction_id = ++Count;
    }
    void Print() const
    {
        cout << "  #" << transaction_id << "  " << date
             << "  From: " << (sender ? to_string(sender) : "CASH")
             << "  To: " << (reciever ? to_string(reciever) : "CASH")
             << "  Rs " << amount << endl;
    }
};

// ==================== TransactionHistory ====================
// Linked-list STACK: tail is the top (newest), head is the bottom (oldest).
class Transaction_History
{
public:
    Transaction *head = nullptr, *tail = nullptr;

    Transaction_History() {}
    Transaction_History(const Transaction_History &) = delete;
    ~Transaction_History()
    {
        Transaction *temp = head;
        while (temp != nullptr)
        {
            Transaction *next = temp->next;
            delete temp;
            temp = next;
        }
    }
    void Push(Transaction *NN)
    {
        if (tail == nullptr)
        {
            head = tail = NN;
        }
        else
        {
            tail->next = NN;
            NN->previous = tail;
            tail = NN;
        }
    }
    void Delete_Transaction(int transaction_id)
    {
        if (head == nullptr)
        {
            cout << "No List" << endl;
            return;
        }
        for (Transaction *temp = head; temp != nullptr; temp = temp->next)
        {
            if (temp->transaction_id != transaction_id)
                continue;
            if (temp->next != nullptr)
                temp->next->previous = temp->previous;
            else
                tail = temp->previous;
            if (temp->previous != nullptr)
                temp->previous->next = temp->next;
            else
                head = temp->next;
            delete temp;
            cout << "Deleted" << endl;
            return;
        }
        cout << "Not in list" << endl;
    }
    void List_Dump() const
    { // full history, oldest first
        if (head == nullptr)
            cout << "  No transactions." << endl;
        for (Transaction *t = head; t != nullptr; t = t->next)
            t->Print();
    }
    void Last(int n) const
    { // newest n, read from the top
        if (tail == nullptr)
            cout << "  No transactions." << endl;
        for (Transaction *t = tail; t != nullptr && n > 0; t = t->previous, n--)
            t->Print();
    }
};

// ==================== Account ====================
// Data shared by every user. The AVL tree stores User pointers.
struct User
{
    int id = 0;
    string name, pin;
    virtual ~User() {}
};

struct Admin : User
{
};

struct Account : User
{
    string dob, type;
    int balance = 0;
    bool active = true;
    Transaction_History history;
};

// ==================== AVLTree ====================
// Self-balancing search tree ordered by item->id. The tree owns the items.
class AVLTree
{
    struct Node
    {
        User *item;
        Node *left = nullptr, *right = nullptr;
        int height = 1;
    };
    Node *root = nullptr;
    int count = 0;

    static int height(Node *n) { return n ? n->height : 0; }
    static void update(Node *n)
    {
        int l = height(n->left), r = height(n->right);
        n->height = 1 + (l > r ? l : r);
    }
    static int balanceFactor(Node *n) { return height(n->left) - height(n->right); }
    Node *rightRotate(Node *y)
    {
        Node *x = y->left;
        y->left = x->right;
        x->right = y;
        update(y);
        update(x);
        return x;
    }
    Node *leftRotate(Node *x)
    {
        Node *y = x->right;
        x->right = y->left;
        y->left = x;
        update(x);
        update(y);
        return y;
    }
    Node *rebalance(Node *n)
    {
        update(n);
        if (balanceFactor(n) > 1)
        {
            if (balanceFactor(n->left) < 0)
                n->left = leftRotate(n->left); // LR
            return rightRotate(n);             // LL
        }
        if (balanceFactor(n) < -1)
        {
            if (balanceFactor(n->right) > 0)
                n->right = rightRotate(n->right); // RL
            return leftRotate(n);                 // RR
        }
        return n;
    }
    Node *insert(Node *n, User *item)
    {
        if (!n)
        {
            count++;
            return new Node{item};
        }
        if (item->id < n->item->id)
            n->left = insert(n->left, item);
        else
            n->right = insert(n->right, item);
        return rebalance(n);
    }
    // Unlinks the smallest node of a subtree and returns the new subtree root
    Node *detachMin(Node *n, Node *&smallest)
    {
        if (!n->left)
        {
            smallest = n;
            return n->right;
        }
        n->left = detachMin(n->left, smallest);
        return rebalance(n);
    }
    Node *remove(Node *n, int id)
    {
        if (!n)
            return nullptr;
        if (id < n->item->id)
            n->left = remove(n->left, id);
        else if (id > n->item->id)
            n->right = remove(n->right, id);
        else
        {
            Node *l = n->left, *r = n->right;
            delete n->item;
            delete n;
            count--;
            if (!r)
                return l;
            Node *successor;
            r = detachMin(r, successor);
            successor->left = l;
            successor->right = r;
            return rebalance(successor);
        }
        return rebalance(n);
    }
    // Copies the users into an array in ID order
    void inorder(Node *n, User *list[], int &i)
    {
        if (!n)
            return;
        inorder(n->left, list, i);
        list[i++] = n->item;
        inorder(n->right, list, i);
    }

public:
    void insert(User *item) { root = insert(root, item); }
    void remove(int id) { root = remove(root, id); }
    User *search(int id)
    {
        Node *n = root;
        while (n && n->item->id != id)
            n = id < n->item->id ? n->left : n->right;
        return n ? n->item : nullptr;
    }
    User **getAll()
    { // caller must delete[] the array
        User **list = new User *[count];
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
int nextId = 1001;

Account *findAccount(int id) { return static_cast<Account *>(accounts.search(id)); }
Admin *findAdmin(int id) { return static_cast<Admin *>(admins.search(id)); }

// ==================== Utils ====================
struct InputClosed
{
}; // thrown when input ends
const int LIMIT = 100000000;

// ---------- Input helpers ----------
string readLine(const string &prompt)
{
    cout << prompt;
    string s;
    if (!getline(cin, s))
        throw InputClosed();
    return s;
}
long long readNumber(const string &prompt, long long lo, long long hi)
{
    while (true)
    {
        string s = readLine(prompt);
        if (!s.empty() && s.size() <= 10 && s.find_first_not_of("0123456789") == string::npos)
        {
            long long v = stoll(s);
            if (v >= lo && v <= hi)
                return v;
        }
        cout << "  Enter a whole number from " << lo << " to " << hi << ".\n";
    }
}
string readPin()
{
    while (true)
    {
        string p = readLine("4-digit PIN: ");
        if (p.size() == 4 && p.find_first_not_of("0123456789") == string::npos)
            return p;
        cout << "  PIN must be exactly 4 digits.\n";
    }
}
string now()
{
    time_t t = time(nullptr);
    char b[20];
    strftime(b, sizeof b, "%Y-%m-%d %H:%M", localtime(&t));
    return b;
}
int ageFrom(const string &dob)
{ // dob = YYYY-MM-DD
    string today = now();
    int age = stoi(today.substr(0, 4)) - stoi(dob.substr(0, 4));
    if (today.substr(5, 5) < dob.substr(5, 5))
        age--;
    return age;
}
bool validDate(const string &d)
{
    if (d.size() != 10 || d[4] != '-' || d[7] != '-')
        return false;
    for (int i = 0; i < 10; i++)
        if (i != 4 && i != 7 && (d[i] < '0' || d[i] > '9'))
            return false;
    int y = stoi(d.substr(0, 4)), m = stoi(d.substr(5, 2)), day = stoi(d.substr(8, 2));
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0))
        days[1] = 29;
    return y >= 1900 && m >= 1 && m <= 12 && day >= 1 && day <= days[m - 1];
}

// ==================== FileHandler ====================
const char *const DATA_FILE = "bank_data.txt";

// N|nextAccountId|lastTxnId   D|admin   A|account   T|owner|txnId|from|to|amount|date
void saveData()
{
    { // keep a backup copy first
        ifstream old(DATA_FILE);
        ofstream backup("bank_data.bak");
        backup << old.rdbuf();
    }
    ofstream out(DATA_FILE);
    out << "N|" << nextId << '|' << Transaction::Count << '\n';
    User **staff = admins.getAll();
    for (int i = 0; i < admins.size(); i++)
        out << "D|" << staff[i]->id << '|' << staff[i]->name << '|' << staff[i]->pin << '\n';
    delete[] staff;

    User **list = accounts.getAll();
    for (int i = 0; i < accounts.size(); i++)
    {
        Account &a = *static_cast<Account *>(list[i]);
        out << "A|" << a.id << '|' << a.name << '|' << a.dob << '|' << a.type << '|'
            << a.balance << '|' << a.active << '|' << a.pin << '\n';
        for (Transaction *t = a.history.head; t != nullptr; t = t->next)
            out << "T|" << a.id << '|' << t->transaction_id << '|' << t->sender << '|'
                << t->reciever << '|' << t->amount << '|' << t->date << '\n';
    }
    delete[] list;
    out.close();
    if (!out)
    {
        cout << "  WARNING: could not save data!\n";
        return;
    }
}

bool loadData()
{
    ifstream in(DATA_FILE);
    if (!in)
        return false;
    string line;
    int lastTxn = 0;
    while (getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        string f[8], part;
        stringstream ss(line);
        for (int n = 0; n < 8 && getline(ss, part, '|'); n++)
            f[n] = part;
        try
        {
            if (f[0] == "N")
            {
                nextId = stoi(f[1]);
                lastTxn = stoi(f[2]);
            }
            else if (f[0] == "D")
            {
                Admin *d = new Admin;
                d->id = stoi(f[1]);
                d->name = f[2];
                d->pin = f[3];
                admins.insert(d);
            }
            else if (f[0] == "A")
            {
                Account *a = new Account;
                a->id = stoi(f[1]);
                a->name = f[2];
                a->dob = f[3];
                a->type = f[4];
                a->balance = stoi(f[5]);
                a->active = f[6] == "1";
                a->pin = f[7];
                accounts.insert(a);
            }
            else if (f[0] == "T")
            {
                Account *a = findAccount(stoi(f[1]));
                if (!a)
                    continue;
                Transaction *t = new Transaction(stoi(f[3]), stoi(f[4]), stoi(f[5]), f[6]);
                t->transaction_id = stoi(f[2]);
                a->history.Push(t);
            }
        }
        catch (...)
        {
            cout << "Bad line in data file: " << line << '\n';
            return false;
        }
    }
    Transaction::Count = lastTxn;
    return true;
}

// ==================== Operations ====================
void showAccount(const Account &a)
{
    cout << "\n  ID: " << a.id << "   Name: " << a.name << "\n  Type: " << a.type
         << "   Status: " << (a.active ? "Active" : "Inactive") << "\n  DOB: " << a.dob
         << "   Age: " << ageFrom(a.dob) << "\n  Balance: Rs " << a.balance << '\n';
}
void changePin(string &pin)
{
    if (readLine("Current PIN: ") != pin)
    {
        cout << "  Wrong PIN.\n";
        return;
    }
    cout << "New ";
    pin = readPin();
    saveData();
    cout << "  PIN changed.\n";
}

// Moves money and pushes the record on both users' history stacks
bool moveMoney(int from, int to, int amount)
{
    Account *s = from ? findAccount(from) : nullptr;
    Account *r = to ? findAccount(to) : nullptr;
    if ((from && !s) || (to && !r) || (s && s->balance < amount))
        return false;
    if (r && r->balance > 2000000000 - amount)
        return false; // prevent overflow
    Transaction *record = new Transaction(from, to, amount, now());
    if (s)
    {
        s->balance -= amount;
        s->history.Push(new Transaction(*record));
    }
    if (r)
    {
        r->balance += amount;
        r->history.Push(new Transaction(*record));
    }
    delete record;
    return true;
}

void transact(int from, int to, int amount)
{
    if (!moveMoney(from, to, amount))
    {
        cout << "  Transaction not possible (check balance).\n";
        return;
    }
    saveData();
    cout << "  Done.\n";
}

// Bank statement between two dates (inclusive)
void statement(const Account &a)
{
    string start = readLine("From date (YYYY-MM-DD): ");
    string end = readLine("To date   (YYYY-MM-DD): ");
    if (!validDate(start) || !validDate(end) || start > end)
    {
        cout << "  Invalid dates.\n";
        return;
    }
    long long after = 0, during = 0; // net change in balance
    cout << "\n  STATEMENT  " << a.name << " (" << a.id << ")\n";
    for (Transaction *t = a.history.head; t != nullptr; t = t->next)
    {
        int change = t->reciever == a.id ? t->amount : -t->amount;
        string day = t->date.substr(0, 10);
        if (day > end)
            after += change;
        else if (day >= start)
        {
            during += change;
            t->Print();
        }
    }
    long long closing = a.balance - after;
    cout << "  Opening balance: Rs " << closing - during
         << "\n  Closing balance: Rs " << closing << '\n';
}

// Cancels the newest transaction in the bank: the stack top with the highest ID
void returnLast()
{
    Transaction *last = nullptr;
    User **list = accounts.getAll();
    for (int i = 0; i < accounts.size(); i++)
    {
        Transaction *top = static_cast<Account *>(list[i])->history.tail;
        if (top && (!last || top->transaction_id > last->transaction_id))
            last = top;
    }
    delete[] list;
    if (!last)
    {
        cout << "  Nothing to return.\n";
        return;
    }
    last->Print();
    if (readNumber("1. Return it  0. Cancel: ", 0, 1) == 0)
        return;
    int id = last->transaction_id, amount = last->amount;
    Account *s = findAccount(last->sender); // nullptr for cash
    Account *r = findAccount(last->reciever);
    if ((last->sender && !s) || (last->reciever && !r))
    {
        cout << "  The other account was deleted.\n";
        return;
    }
    if (r && r->balance < amount)
    {
        cout << "  Receiver no longer has enough balance.\n";
        return;
    }
    if (s)
    {
        s->balance += amount;
        s->history.Delete_Transaction(id);
    }
    if (r)
    {
        r->balance -= amount;
        r->history.Delete_Transaction(id);
    }
    saveData();
    cout << "  Money returned.\n";
}

// ==================== AdminMenu ====================
// ---------- Admin ----------
void createAccount()
{
    Account *p = new Account;
    Account &a = *p;
    do
        a.name = readLine("Name: ");
    while (a.name.empty() || a.name.find('|') != string::npos);
    while (true)
    {
        a.dob = readLine("DOB (YYYY-MM-DD): ");
        if (validDate(a.dob) && ageFrom(a.dob) >= 18)
            break;
        cout << "  Invalid date, or holder is under 18.\n";
    }
    a.type = readNumber("1. Savings  2. Checking: ", 1, 2) == 1 ? "Savings" : "Checking";
    long long first = (int)readNumber("Opening deposit: ", 0, LIMIT);
    a.pin = readPin();
    a.id = nextId++;
    accounts.insert(p);
    if (first)
        moveMoney(0, a.id, first);
    saveData();
    cout << "  Account created. ID: " << a.id << '\n';
}
void merge(Account **a, Account **tmp, int lo, int mid, int hi)
{
    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi)
        tmp[k++] = a[i]->balance >= a[j]->balance ? a[i++] : a[j++];
    while (i <= mid)
        tmp[k++] = a[i++];
    while (j <= hi)
        tmp[k++] = a[j++];
    for (k = lo; k <= hi; k++)
        a[k] = tmp[k];
}
void mergeSort(Account **a, Account **tmp, int lo, int hi)
{ // O(n log n)
    if (lo >= hi)
        return;
    int mid = (lo + hi) / 2;
    mergeSort(a, tmp, lo, mid);
    mergeSort(a, tmp, mid + 1, hi);
    merge(a, tmp, lo, mid, hi);
}
void printRow(const Account &a)
{
    cout << "  " << a.id << "  " << a.name << "  " << a.type << "  Rs " << a.balance
         << (a.active ? "" : "  [Inactive]") << '\n';
}
void listByBalance()
{
    int n = accounts.size();
    if (!n)
        return;
    User **list = accounts.getAll();
    Account **arr = new Account *[n], **tmp = new Account *[n];
    for (int i = 0; i < n; i++)
        arr[i] = static_cast<Account *>(list[i]);
    mergeSort(arr, tmp, 0, n - 1);
    for (int i = 0; i < n; i++)
        printRow(*arr[i]);
    delete[] list;
    delete[] arr;
    delete[] tmp;
}

void listById()
{
    User **list = accounts.getAll();
    for (int i = 0; i < accounts.size(); i++)
        printRow(*static_cast<Account *>(list[i]));
    delete[] list;
}

void bankReport()
{
    long long total = 0;
    int active = 0, savings = 0;
    User **list = accounts.getAll();
    for (int i = 0; i < accounts.size(); i++)
    {
        Account *a = static_cast<Account *>(list[i]);
        total += a->balance;
        if (a->active)
            active++;
        if (a->type == "Savings")
            savings++;
    }
    delete[] list;
    cout << "\n  Accounts: " << accounts.size() << " (active " << active << ")\n  Savings: "
         << savings << "   Checking: " << accounts.size() - savings
         << "\n  Total deposits held: Rs " << total
         << "\n  AVL tree height: " << accounts.treeHeight() << '\n';
}

Account *askAccount()
{
    Account *a = findAccount(readNumber("Account ID: ", 1, 999999999));
    if (!a)
        cout << "  Account not found.\n";
    return a;
}
void adminMenu(int adminId)
{
    while (true)
    {
        cout << "\n--- Admin ---\n1. Create account  2. Delete account  3. Search account\n"
                "4. Activate/Deactivate  5. List by ID\n"
                "9. Change PIN  0. Logout\n";
        int c = readNumber("Choice: ", 0, 9);
        if (c == 0)
            return;
        if (c == 1)
            createAccount();
        else if (c >= 2 && c <= 4)
        {
            Account *a = askAccount();
            if (!a)
                continue;
            showAccount(*a);
            if (c == 3)
                a->history.Last(5);
            else if (c == 4)
            {
                a->active = !a->active;
                saveData();
                cout << "  Now " << (a->active ? "Active" : "Inactive") << ".\n";
            }
            else
            {
                cout << "  Pay out Rs " << a->balance << " to the holder before closing.\n";
                if (readNumber("1. Delete  0. Cancel: ", 0, 1) == 1)
                {
                    accounts.remove(a->id);
                    saveData();
                    cout << "  Deleted.\n";
                }
            }
        }
        else if (c == 5)
            listById();
        else if (c == 6)
            listByBalance();
        else if (c == 7)
            returnLast();
        else if (c == 8)
            bankReport();
        else
            changePin(findAdmin(adminId)->pin);
    }
}

// ==================== HolderMenu ====================
void holderMenu(int id)
{
    while (true)
    {
        Account *a = findAccount(id);
        cout << "\n--- " << a->name << " ---\n1. Details  2. Deposit  3. Withdraw  4. Transfer\n"
                                       "5. Last 5 transactions  6. Bank statement  7. Full history  8. Change PIN  0. Logout\n";
        int c = readNumber("Choice: ", 0, 8);
        if (c == 0)
            return;
        if (c == 1)
            showAccount(*a);
        else if (c == 2)
            transact(0, id, readNumber("Amount: ", 1, LIMIT));
        else if (c == 3)
            transact(id, 0, readNumber("Amount: ", 1, LIMIT));
        else if (c == 4)
        {
            int to = readNumber("Receiver ID: ", 1, 999999999);
            Account *r = findAccount(to);
            if (!r || !r->active || to == id)
            {
                cout << "  Invalid receiver.\n";
                continue;
            }
            cout << "  Receiver: " << r->name << '\n';
            transact(id, to, readNumber("Amount: ", 1, LIMIT));
        }
        else if (c == 5)
            a->history.Last(5);
        else if (c == 6)
            statement(*a);
        else if (c == 7)
            a->history.List_Dump();
        else
            changePin(a->pin);
    }
}

// ==================== main ====================
void login(bool isAdmin)
{
    int id = readNumber("ID: ", 1, 999999999);
    Admin *ad = isAdmin ? findAdmin(id) : nullptr;
    Account *ac = isAdmin ? nullptr : findAccount(id);
    if (!ad && !ac)
    {
        cout << "  ID not found.\n";
        return;
    }
    if (ac && !ac->active)
    {
        cout << "  Account inactive. Contact the bank.\n";
        return;
    }
    for (int tries = 3; tries > 0; tries--)
    {
        if (readLine("PIN: ") == (ad ? ad->pin : ac->pin))
        {
            if (isAdmin)
                adminMenu(id);
            else
                holderMenu(id);
            return;
        }
        cout << "  Wrong PIN. Tries left: " << tries - 1 << '\n';
    }
    if (ac)
    {
        ac->active = false;
        saveData();
        cout << "  Account locked.\n";
    }
}

int main()
{
    if (!loadData())
    {
        cout << "Cannot load " << DATA_FILE << ". Run the program from its folder.\n";
        return 1;
    }
    try
    {
        while (true)
        {
            cout << "\n===== BANK =====\n1. Admin login  2. Account holder login  0. Exit\n";
            int c = readNumber("Choice: ", 0, 2);
            if (c == 0)
                return 0;
            login(c == 1);
        }
    }
    catch (InputClosed &)
    {
        return 0;
    }
}
