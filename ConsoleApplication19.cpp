// Inventory Management System


#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
using namespace std;

const string FILE_NAME = "products.txt";

// ---------- Product ----------
class Product {
private:
    int id;
    string name;
    int quantity;
    double price;

public:
    Product(int id = 0, string name = "", int quantity = 0, double price = 0)
        : id(id), name(name), quantity(quantity), price(price) {
    }

    int getId() const { return id; }
    string getName() const { return name; }
    int getQuantity() const { return quantity; }
    double getPrice() const { return price; }

    void setName(const string& n) { name = n; }
    void setQuantity(int q) { quantity = q; }
    void setPrice(double p) { price = p; }

    void display() const {
        cout << left << setw(8) << id << setw(25) << name
            << setw(10) << quantity
            << fixed << setprecision(2) << price << '\n';
    }
};

void printHeader() {
    cout << '\n' << left << setw(8) << "ID" << setw(25) << "Name"
        << setw(10) << "Qty" << "Price" << '\n'
        << string(52, '-') << '\n';
}

// ---------- Binary Search Tree ----------
class Inventory {
private:
    struct Node {
        Product data;
        Node* left;
        Node* right;
        Node(const Product& p) : data(p), left(nullptr), right(nullptr) {}
    };

    Node* root;

    bool insert(Node*& node, const Product& p) {
        if (node == nullptr) {
            node = new Node(p);
            return true;
        }
        if (p.getId() < node->data.getId()) return insert(node->left, p);
        if (p.getId() > node->data.getId()) return insert(node->right, p);
        return false; // duplicate ID
    }

    bool remove(Node*& node, int id) {
        if (node == nullptr) return false;
        if (id < node->data.getId()) return remove(node->left, id);
        if (id > node->data.getId()) return remove(node->right, id);

        if (node->left != nullptr && node->right != nullptr) {
            // Two children: replace with the smallest node on the right
            Node* successor = node->right;
            while (successor->left != nullptr) successor = successor->left;
            node->data = successor->data;
            return remove(node->right, successor->data.getId());
        }
        // Zero or one child
        Node* old = node;
        node = (node->left != nullptr) ? node->left : node->right;
        delete old;
        return true;
    }

    void inOrder(Node* node) const {
        if (node == nullptr) return;
        inOrder(node->left);
        node->data.display();
        inOrder(node->right);
    }

    int showLowStock(Node* node, int limit) const {
        if (node == nullptr) return 0;
        int count = showLowStock(node->left, limit);
        if (node->data.getQuantity() <= limit) {
            node->data.display();
            count++;
        }
        return count + showLowStock(node->right, limit);
    }

    int searchByName(Node* node, const string& key) const {
        if (node == nullptr) return 0;
        int count = searchByName(node->left, key);
        if (toLower(node->data.getName()).find(key) != string::npos) {
            node->data.display();
            count++;
        }
        return count + searchByName(node->right, key);
    }

    // Pre-order saving keeps the same tree shape after loading
    void save(Node* node, ofstream& out) const {
        if (node == nullptr) return;
        const Product& p = node->data;
        out << p.getId() << ' ' << p.getQuantity() << ' '
            << fixed << setprecision(2) << p.getPrice() << ' '
            << p.getName() << '\n';
        save(node->left, out);
        save(node->right, out);
    }

    void destroy(Node* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    static string toLower(string s) {
        for (char& c : s) c = tolower(static_cast<unsigned char>(c));
        return s;
    }

    Inventory() : root(nullptr) {}
    ~Inventory() { destroy(root); }
    Inventory(const Inventory&) = delete;
    Inventory& operator=(const Inventory&) = delete;

    bool add(const Product& p) { return insert(root, p); }
    bool removeById(int id) { return remove(root, id); }
    bool isEmpty() const { return root == nullptr; }

    Product* find(int id) const {
        Node* current = root;
        while (current != nullptr) {
            if (id == current->data.getId()) return &current->data;
            current = (id < current->data.getId()) ? current->left : current->right;
        }
        return nullptr;
    }

    void displayAll() const { printHeader(); inOrder(root); }

    int findByName(const string& key) const {
        printHeader();
        return searchByName(root, toLower(key));
    }

    int lowStock(int limit) const {
        printHeader();
        return showLowStock(root, limit);
    }

    void saveToFile() const {
        ofstream out(FILE_NAME);
        if (!out) {
            cout << "Warning: could not save the file!\n";
            return;
        }
        save(root, out);
    }

    void loadFromFile() {
        ifstream in(FILE_NAME);
        int id, quantity;
        double price;
        string name;
        while (in >> id >> quantity >> price && getline(in >> ws, name))
            add(Product(id, name, quantity, price));
    }
};

// ---------- Input validation ----------
string readText(const string& message) {
    string line;
    while (true) {
        cout << message;
        if (!getline(cin, line)) exit(0);
        size_t start = line.find_first_not_of(" \t");
        if (start != string::npos) return line.substr(start);
        cout << "This field cannot be empty.\n";
    }
}

template <typename T>
T readNumber(const string& message) {
    while (true) {
        stringstream ss(readText(message));
        T value;
        char extra;
        if (ss >> value && !(ss >> extra) && value >= 0) return value;
        cout << "Invalid input, enter a non-negative number.\n";
    }
}

// ---------- Menu operations ----------
void addProduct(Inventory& inv) {
    int id = readNumber<int>("Product ID: ");
    if (inv.find(id)) {
        cout << "This ID already exists.\n";
        return;
    }
    string name = readText("Name: ");
    int quantity = readNumber<int>("Quantity: ");
    double price = readNumber<double>("Price: ");
    inv.add(Product(id, name, quantity, price));
    inv.saveToFile();
    cout << "Product added.\n";
}

void updateProduct(Inventory& inv) {
    Product* p = inv.find(readNumber<int>("Product ID: "));
    if (!p) {
        cout << "Product not found.\n";
        return;
    }
    printHeader();
    p->display();
    p->setName(readText("New name: "));
    p->setQuantity(readNumber<int>("New quantity: "));
    p->setPrice(readNumber<double>("New price: "));
    inv.saveToFile();
    cout << "Product updated.\n";
}

void deleteProduct(Inventory& inv) {
    if (inv.removeById(readNumber<int>("Product ID: "))) {
        inv.saveToFile();
        cout << "Product deleted.\n";
    }
    else {
        cout << "Product not found.\n";
    }
}

void searchProduct(const Inventory& inv) {
    int choice = readNumber<int>("Search by (1) ID or (2) Name: ");
    if (choice == 1) {
        Product* p = inv.find(readNumber<int>("Product ID: "));
        if (p) { printHeader(); p->display(); }
        else cout << "Product not found.\n";
    }
    else if (choice == 2) {
        if (inv.findByName(readText("Name: ")) == 0)
            cout << "No matching products.\n";
    }
    else {
        cout << "Invalid choice.\n";
    }
}

int main() {
    Inventory inv;
    inv.loadFromFile();

    while (true) {
        cout << "\n===== Inventory Management System =====\n"
            << "1. Add product\n"
            << "2. Update product\n"
            << "3. Delete product\n"
            << "4. Search for a product\n"
            << "5. Check low stock\n"
            << "6. Display all products\n"
            << "0. Exit\n";

        switch (readNumber<int>("Choice: ")) {
        case 1: addProduct(inv); break;
        case 2: updateProduct(inv); break;
        case 3: deleteProduct(inv); break;
        case 4: searchProduct(inv); break;
        case 5: {
            int limit = readNumber<int>("Show products with quantity <= ");
            if (inv.lowStock(limit) == 0) cout << "No products found.\n";
            break;
        }
        case 6:
            if (inv.isEmpty()) cout << "Inventory is empty.\n";
            else inv.displayAll();
            break;
        case 0: return 0;
        default: cout << "Invalid choice.\n";
        }
    }
}
