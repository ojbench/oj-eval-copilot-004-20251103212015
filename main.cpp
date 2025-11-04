#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <cstring>
#include <iomanip>

using namespace std;

const int MAX_STRING_LEN = 65;
const int MAX_KEYWORD_LEN = 65;

struct User {
    char userID[31];
    char password[31];
    char username[31];
    int privilege;
    
    User() {
        memset(userID, 0, sizeof(userID));
        memset(password, 0, sizeof(password));
        memset(username, 0, sizeof(username));
        privilege = 0;
    }
};

struct Book {
    char ISBN[21];
    char bookName[61];
    char author[61];
    char keyword[61];
    double price;
    long long quantity;
    
    Book() {
        memset(ISBN, 0, sizeof(ISBN));
        memset(bookName, 0, sizeof(bookName));
        memset(author, 0, sizeof(author));
        memset(keyword, 0, sizeof(keyword));
        price = 0.0;
        quantity = 0;
    }
    
    bool operator<(const Book& other) const {
        return strcmp(ISBN, other.ISBN) < 0;
    }
};

struct Transaction {
    double amount;
    bool isIncome;
};

class BookstoreSystem {
private:
    map<string, User> users;
    map<string, Book> books;
    vector<Transaction> transactions;
    vector<pair<int, string>> loginStack; // (privilege, userID)
    vector<string> selectedBooks; // ISBN selected by each login stack entry
    vector<string> logs;
    
    bool isLoggedIn() {
        return !loginStack.empty();
    }
    
    int getCurrentPrivilege() {
        return isLoggedIn() ? loginStack.back().first : 0;
    }
    
    string getCurrentUser() {
        return isLoggedIn() ? loginStack.back().second : "";
    }
    
    bool checkPrivilege(int required) {
        return getCurrentPrivilege() >= required;
    }
    
    bool isValidUserID(const string& str) {
        if (str.empty() || str.length() > 30) return false;
        for (char c : str) {
            if (!isalnum(c) && c != '_') return false;
        }
        return true;
    }
    
    bool isValidPassword(const string& str) {
        return isValidUserID(str);
    }
    
    bool isValidUsername(const string& str) {
        if (str.empty() || str.length() > 30) return false;
        for (char c : str) {
            if (c < 33 || c > 126) return false;
        }
        return true;
    }
    
    bool isValidISBN(const string& str) {
        if (str.empty() || str.length() > 20) return false;
        for (char c : str) {
            if (c < 33 || c > 126) return false;
        }
        return true;
    }
    
    bool isValidBookString(const string& str) {
        if (str.empty() || str.length() > 60) return false;
        for (char c : str) {
            if (c < 33 || c > 126 || c == '"') return false;
        }
        return true;
    }
    
    bool isValidKeyword(const string& str) {
        if (str.empty() || str.length() > 60) return false;
        vector<string> parts;
        stringstream ss(str);
        string part;
        set<string> seen;
        
        size_t pos = 0;
        while (pos < str.length()) {
            size_t next = str.find('|', pos);
            if (next == string::npos) next = str.length();
            string segment = str.substr(pos, next - pos);
            if (segment.empty()) return false;
            if (seen.count(segment)) return false;
            seen.insert(segment);
            for (char c : segment) {
                if (c < 33 || c > 126 || c == '"') return false;
            }
            pos = next + 1;
        }
        return true;
    }
    
    bool isValidPrice(const string& str) {
        if (str.empty() || str.length() > 13) return false;
        int dotCount = 0;
        for (char c : str) {
            if (c == '.') {
                dotCount++;
                if (dotCount > 1) return false;
            } else if (!isdigit(c)) {
                return false;
            }
        }
        return true;
    }
    
    bool isValidQuantity(const string& str) {
        if (str.empty() || str.length() > 10) return false;
        for (char c : str) {
            if (!isdigit(c)) return false;
        }
        return true;
    }
    
    void saveData() {
        // Save users
        ofstream userFile("users.dat", ios::binary);
        int userCount = users.size();
        userFile.write((char*)&userCount, sizeof(int));
        for (auto& p : users) {
            userFile.write((char*)&p.second, sizeof(User));
        }
        userFile.close();
        
        // Save books
        ofstream bookFile("books.dat", ios::binary);
        int bookCount = books.size();
        bookFile.write((char*)&bookCount, sizeof(int));
        for (auto& p : books) {
            bookFile.write((char*)&p.second, sizeof(Book));
        }
        bookFile.close();
        
        // Save transactions
        ofstream transFile("transactions.dat", ios::binary);
        int transCount = transactions.size();
        transFile.write((char*)&transCount, sizeof(int));
        for (auto& t : transactions) {
            transFile.write((char*)&t, sizeof(Transaction));
        }
        transFile.close();
    }
    
    void loadData() {
        // Load users
        ifstream userFile("users.dat", ios::binary);
        if (userFile.good()) {
            int userCount;
            userFile.read((char*)&userCount, sizeof(int));
            for (int i = 0; i < userCount; i++) {
                User u;
                userFile.read((char*)&u, sizeof(User));
                users[u.userID] = u;
            }
            userFile.close();
        }
        
        // Load books
        ifstream bookFile("books.dat", ios::binary);
        if (bookFile.good()) {
            int bookCount;
            bookFile.read((char*)&bookCount, sizeof(int));
            for (int i = 0; i < bookCount; i++) {
                Book b;
                bookFile.read((char*)&b, sizeof(Book));
                books[b.ISBN] = b;
            }
            bookFile.close();
        }
        
        // Load transactions
        ifstream transFile("transactions.dat", ios::binary);
        if (transFile.good()) {
            int transCount;
            transFile.read((char*)&transCount, sizeof(int));
            for (int i = 0; i < transCount; i++) {
                Transaction t;
                transFile.read((char*)&t, sizeof(Transaction));
                transactions.push_back(t);
            }
            transFile.close();
        }
    }
    
    void initialize() {
        loadData();
        if (users.empty()) {
            User root;
            strcpy(root.userID, "root");
            strcpy(root.password, "sjtu");
            strcpy(root.username, "root");
            root.privilege = 7;
            users["root"] = root;
            saveData();
        }
    }
    
public:
    BookstoreSystem() {
        initialize();
    }
    
    ~BookstoreSystem() {
        saveData();
    }
    
    void su(const string& userID, const string& password = "") {
        if (!isValidUserID(userID)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (users.find(userID) == users.end()) {
            cout << "Invalid" << endl;
            return;
        }
        
        User& u = users[userID];
        
        if (password.empty()) {
            if (getCurrentPrivilege() <= u.privilege) {
                cout << "Invalid" << endl;
                return;
            }
        } else {
            if (!isValidPassword(password) || strcmp(u.password, password.c_str()) != 0) {
                cout << "Invalid" << endl;
                return;
            }
        }
        
        loginStack.push_back({u.privilege, userID});
        selectedBooks.push_back(""); // No book selected initially
    }
    
    void logout() {
        if (!checkPrivilege(1)) {
            cout << "Invalid" << endl;
            return;
        }
        
        loginStack.pop_back();
        selectedBooks.pop_back();
    }
    
    void registerUser(const string& userID, const string& password, const string& username) {
        if (!isValidUserID(userID) || !isValidPassword(password) || !isValidUsername(username)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (users.find(userID) != users.end()) {
            cout << "Invalid" << endl;
            return;
        }
        
        User u;
        strcpy(u.userID, userID.c_str());
        strcpy(u.password, password.c_str());
        strcpy(u.username, username.c_str());
        u.privilege = 1;
        users[userID] = u;
    }
    
    void passwd(const string& userID, const string& currentPassword, const string& newPassword) {
        if (!checkPrivilege(1)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (!isValidUserID(userID) || !isValidPassword(newPassword)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (users.find(userID) == users.end()) {
            cout << "Invalid" << endl;
            return;
        }
        
        User& u = users[userID];
        
        if (currentPassword.empty()) {
            if (getCurrentPrivilege() != 7) {
                cout << "Invalid" << endl;
                return;
            }
        } else {
            if (!isValidPassword(currentPassword) || strcmp(u.password, currentPassword.c_str()) != 0) {
                cout << "Invalid" << endl;
                return;
            }
        }
        
        strcpy(u.password, newPassword.c_str());
    }
    
    void useradd(const string& userID, const string& password, int privilege, const string& username) {
        if (!checkPrivilege(3)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (!isValidUserID(userID) || !isValidPassword(password) || !isValidUsername(username)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (privilege != 1 && privilege != 3 && privilege != 7) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (privilege >= getCurrentPrivilege()) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (users.find(userID) != users.end()) {
            cout << "Invalid" << endl;
            return;
        }
        
        User u;
        strcpy(u.userID, userID.c_str());
        strcpy(u.password, password.c_str());
        strcpy(u.username, username.c_str());
        u.privilege = privilege;
        users[userID] = u;
    }
    
    void deleteUser(const string& userID) {
        if (!checkPrivilege(7)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (!isValidUserID(userID)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (users.find(userID) == users.end()) {
            cout << "Invalid" << endl;
            return;
        }
        
        for (auto& p : loginStack) {
            if (p.second == userID) {
                cout << "Invalid" << endl;
                return;
            }
        }
        
        users.erase(userID);
    }
    
    void show(const string& param = "") {
        if (!checkPrivilege(1)) {
            cout << "Invalid" << endl;
            return;
        }
        
        vector<Book> results;
        
        if (param.empty()) {
            for (auto& p : books) {
                results.push_back(p.second);
            }
        } else {
            size_t eqPos = param.find('=');
            if (eqPos == string::npos) {
                cout << "Invalid" << endl;
                return;
            }
            
            string type = param.substr(0, eqPos);
            string value = param.substr(eqPos + 1);
            
            if (type == "-ISBN") {
                if (!isValidISBN(value)) {
                    cout << "Invalid" << endl;
                    return;
                }
                if (books.find(value) != books.end()) {
                    results.push_back(books[value]);
                }
            } else if (type == "-name") {
                if (value.length() < 2 || value[0] != '"' || value[value.length()-1] != '"') {
                    cout << "Invalid" << endl;
                    return;
                }
                value = value.substr(1, value.length() - 2);
                if (!isValidBookString(value)) {
                    cout << "Invalid" << endl;
                    return;
                }
                for (auto& p : books) {
                    if (strcmp(p.second.bookName, value.c_str()) == 0) {
                        results.push_back(p.second);
                    }
                }
            } else if (type == "-author") {
                if (value.length() < 2 || value[0] != '"' || value[value.length()-1] != '"') {
                    cout << "Invalid" << endl;
                    return;
                }
                value = value.substr(1, value.length() - 2);
                if (!isValidBookString(value)) {
                    cout << "Invalid" << endl;
                    return;
                }
                for (auto& p : books) {
                    if (strcmp(p.second.author, value.c_str()) == 0) {
                        results.push_back(p.second);
                    }
                }
            } else if (type == "-keyword") {
                if (value.length() < 2 || value[0] != '"' || value[value.length()-1] != '"') {
                    cout << "Invalid" << endl;
                    return;
                }
                value = value.substr(1, value.length() - 2);
                if (value.find('|') != string::npos) {
                    cout << "Invalid" << endl;
                    return;
                }
                if (!isValidBookString(value)) {
                    cout << "Invalid" << endl;
                    return;
                }
                for (auto& p : books) {
                    string keywords = p.second.keyword;
                    size_t pos = 0;
                    bool found = false;
                    while (pos < keywords.length()) {
                        size_t next = keywords.find('|', pos);
                        if (next == string::npos) next = keywords.length();
                        string kw = keywords.substr(pos, next - pos);
                        if (kw == value) {
                            found = true;
                            break;
                        }
                        pos = next + 1;
                    }
                    if (found) {
                        results.push_back(p.second);
                    }
                }
            } else {
                cout << "Invalid" << endl;
                return;
            }
        }
        
        sort(results.begin(), results.end());
        
        if (results.empty()) {
            cout << endl;
        } else {
            for (auto& book : results) {
                cout << book.ISBN << "\t" << book.bookName << "\t" << book.author 
                     << "\t" << book.keyword << "\t" << fixed << setprecision(2) 
                     << book.price << "\t" << book.quantity << endl;
            }
        }
    }
    
    void buy(const string& ISBN, long long quantity) {
        if (!checkPrivilege(1)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (!isValidISBN(ISBN)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (quantity <= 0) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (books.find(ISBN) == books.end()) {
            cout << "Invalid" << endl;
            return;
        }
        
        Book& book = books[ISBN];
        if (book.quantity < quantity) {
            cout << "Invalid" << endl;
            return;
        }
        
        double total = book.price * quantity;
        book.quantity -= quantity;
        
        Transaction t;
        t.amount = total;
        t.isIncome = true;
        transactions.push_back(t);
        
        cout << fixed << setprecision(2) << total << endl;
    }
    
    void select(const string& ISBN) {
        if (!checkPrivilege(3)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (!isValidISBN(ISBN)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (books.find(ISBN) == books.end()) {
            Book b;
            strcpy(b.ISBN, ISBN.c_str());
            books[ISBN] = b;
        }
        
        selectedBooks[selectedBooks.size() - 1] = ISBN;
    }
    
    void modify(const vector<pair<string, string>>& params) {
        if (!checkPrivilege(3)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (selectedBooks.empty() || selectedBooks[selectedBooks.size() - 1].empty()) {
            cout << "Invalid" << endl;
            return;
        }
        
        string ISBN = selectedBooks[selectedBooks.size() - 1];
        
        set<string> paramTypes;
        string newISBN = "";
        
        for (auto& p : params) {
            if (paramTypes.count(p.first)) {
                cout << "Invalid" << endl;
                return;
            }
            paramTypes.insert(p.first);
            
            if (p.first == "-ISBN") {
                if (!isValidISBN(p.second)) {
                    cout << "Invalid" << endl;
                    return;
                }
                if (p.second == ISBN) {
                    cout << "Invalid" << endl;
                    return;
                }
                if (books.find(p.second) != books.end()) {
                    cout << "Invalid" << endl;
                    return;
                }
                newISBN = p.second;
            } else if (p.first == "-name") {
                string value = p.second;
                if (value.length() < 2 || value[0] != '"' || value[value.length()-1] != '"') {
                    cout << "Invalid" << endl;
                    return;
                }
                value = value.substr(1, value.length() - 2);
                if (!isValidBookString(value)) {
                    cout << "Invalid" << endl;
                    return;
                }
                strcpy(books[ISBN].bookName, value.c_str());
            } else if (p.first == "-author") {
                string value = p.second;
                if (value.length() < 2 || value[0] != '"' || value[value.length()-1] != '"') {
                    cout << "Invalid" << endl;
                    return;
                }
                value = value.substr(1, value.length() - 2);
                if (!isValidBookString(value)) {
                    cout << "Invalid" << endl;
                    return;
                }
                strcpy(books[ISBN].author, value.c_str());
            } else if (p.first == "-keyword") {
                string value = p.second;
                if (value.length() < 2 || value[0] != '"' || value[value.length()-1] != '"') {
                    cout << "Invalid" << endl;
                    return;
                }
                value = value.substr(1, value.length() - 2);
                if (!isValidKeyword(value)) {
                    cout << "Invalid" << endl;
                    return;
                }
                strcpy(books[ISBN].keyword, value.c_str());
            } else if (p.first == "-price") {
                if (!isValidPrice(p.second)) {
                    cout << "Invalid" << endl;
                    return;
                }
                books[ISBN].price = stod(p.second);
            }
        }
        
        if (!newISBN.empty()) {
            Book book = books[ISBN];
            books.erase(ISBN);
            strcpy(book.ISBN, newISBN.c_str());
            books[newISBN] = book;
            
            // Update all login instances that have this book selected
            for (size_t i = 0; i < selectedBooks.size(); i++) {
                if (selectedBooks[i] == ISBN) {
                    selectedBooks[i] = newISBN;
                }
            }
        }
    }
    
    void import(long long quantity, double totalCost) {
        if (!checkPrivilege(3)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (selectedBooks.empty() || selectedBooks[selectedBooks.size() - 1].empty()) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (quantity <= 0 || totalCost <= 0) {
            cout << "Invalid" << endl;
            return;
        }
        
        string ISBN = selectedBooks[selectedBooks.size() - 1];
        Book& book = books[ISBN];
        book.quantity += quantity;
        
        Transaction t;
        t.amount = totalCost;
        t.isIncome = false;
        transactions.push_back(t);
    }
    
    void showFinance(int count = -1) {
        if (!checkPrivilege(7)) {
            cout << "Invalid" << endl;
            return;
        }
        
        if (count == 0) {
            cout << endl;
            return;
        }
        
        if (count == -1) {
            count = transactions.size();
        }
        
        if (count > (int)transactions.size()) {
            cout << "Invalid" << endl;
            return;
        }
        
        double income = 0, expenditure = 0;
        int start = transactions.size() - count;
        
        for (int i = start; i < (int)transactions.size(); i++) {
            if (transactions[i].isIncome) {
                income += transactions[i].amount;
            } else {
                expenditure += transactions[i].amount;
            }
        }
        
        cout << "+ " << fixed << setprecision(2) << income 
             << " - " << expenditure << endl;
    }
    
    void reportFinance() {
        if (!checkPrivilege(7)) {
            cout << "Invalid" << endl;
            return;
        }
        cout << endl;
    }
    
    void reportEmployee() {
        if (!checkPrivilege(7)) {
            cout << "Invalid" << endl;
            return;
        }
        cout << endl;
    }
    
    void log() {
        if (!checkPrivilege(7)) {
            cout << "Invalid" << endl;
            return;
        }
        cout << endl;
    }
    
    void processCommand(const string& line) {
        if (line.empty()) return;
        
        try {
            stringstream ss(line);
            string cmd;
            ss >> cmd;
            
            if (cmd == "quit" || cmd == "exit") {
                saveData();
                exit(0);
            } else if (cmd == "su") {
                string userID, password;
                if (!(ss >> userID)) {
                    cout << "Invalid" << endl;
                    return;
                }
                if (ss >> password) {
                    su(userID, password);
                } else {
                    su(userID);
                }
            } else if (cmd == "logout") {
                logout();
            } else if (cmd == "register") {
                string userID, password, username, extra;
                if (!(ss >> userID >> password >> username)) {
                    cout << "Invalid" << endl;
                    return;
                }
                if (ss >> extra) {
                    cout << "Invalid" << endl;
                    return;
                }
                registerUser(userID, password, username);
            } else if (cmd == "passwd") {
                string userID, p1, p2;
                if (!(ss >> userID >> p1)) {
                    cout << "Invalid" << endl;
                    return;
                }
                if (ss >> p2) {
                    passwd(userID, p1, p2);
                } else {
                    passwd(userID, "", p1);
                }
            } else if (cmd == "useradd") {
                string userID, password, privilegeStr, username, extra;
                if (!(ss >> userID >> password >> privilegeStr >> username)) {
                    cout << "Invalid" << endl;
                    return;
                }
                if (ss >> extra) {
                    cout << "Invalid" << endl;
                    return;
                }
                int privilege = stoi(privilegeStr);
                useradd(userID, password, privilege, username);
            } else if (cmd == "delete") {
                string userID;
                if (!(ss >> userID)) {
                    cout << "Invalid" << endl;
                    return;
                }
                deleteUser(userID);
            } else if (cmd == "show") {
                string param;
                ss >> param;
                if (param == "finance") {
                    string countStr;
                    if (ss >> countStr) {
                        int count = stoi(countStr);
                        showFinance(count);
                    } else {
                        showFinance();
                    }
                } else {
                    show(param);
                }
            } else if (cmd == "buy") {
                string ISBN, quantityStr;
                if (!(ss >> ISBN >> quantityStr)) {
                    cout << "Invalid" << endl;
                    return;
                }
                long long quantity = stoll(quantityStr);
                buy(ISBN, quantity);
            } else if (cmd == "select") {
                string ISBN;
                if (!(ss >> ISBN)) {
                    cout << "Invalid" << endl;
                    return;
                }
                select(ISBN);
            } else if (cmd == "modify") {
                vector<pair<string, string>> params;
                string param;
                while (ss >> param) {
                    size_t eqPos = param.find('=');
                    if (eqPos != string::npos) {
                        string type = param.substr(0, eqPos);
                        string value = param.substr(eqPos + 1);
                        params.push_back({type, value});
                    }
                }
                if (params.empty()) {
                    cout << "Invalid" << endl;
                    return;
                }
                modify(params);
            } else if (cmd == "import") {
                string quantityStr, totalCostStr;
                if (!(ss >> quantityStr >> totalCostStr)) {
                    cout << "Invalid" << endl;
                    return;
                }
                long long quantity = stoll(quantityStr);
                double totalCost = stod(totalCostStr);
                import(quantity, totalCost);
            } else if (cmd == "report") {
                string type;
                if (!(ss >> type)) {
                    cout << "Invalid" << endl;
                    return;
                }
                if (type == "finance") {
                    reportFinance();
                } else if (type == "employee") {
                    reportEmployee();
                } else {
                    cout << "Invalid" << endl;
                }
            } else if (cmd == "log") {
                log();
            } else {
                cout << "Invalid" << endl;
            }
        } catch (...) {
            cout << "Invalid" << endl;
        }
    }
};

int main() {
    BookstoreSystem system;
    string line;
    
    while (getline(cin, line)) {
        // Trim leading and trailing spaces
        size_t start = 0;
        while (start < line.length() && line[start] == ' ') start++;
        size_t end = line.length();
        while (end > start && line[end-1] == ' ') end--;
        line = line.substr(start, end - start);
        
        // Replace multiple spaces with single space
        string normalized;
        bool lastWasSpace = false;
        for (char c : line) {
            if (c == ' ') {
                if (!lastWasSpace) {
                    normalized += c;
                    lastWasSpace = true;
                }
            } else {
                normalized += c;
                lastWasSpace = false;
            }
        }
        
        system.processCommand(normalized);
    }
    
    return 0;
}
