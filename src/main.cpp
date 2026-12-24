#include <sqlite3.h>

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

class Database {
    sqlite3* db_ = nullptr;

public:
    explicit Database(const std::string& filename) {
        if (sqlite3_open(filename.c_str(), &db_) != SQLITE_OK) {
            std::string error = db_ ? sqlite3_errmsg(db_) : "Unable to open database";
            if (db_) sqlite3_close(db_);
            db_ = nullptr;
            throw std::runtime_error(error);
        }
        execute("PRAGMA foreign_keys = ON;");
        execute(R"SQL(
            CREATE TABLE IF NOT EXISTS products (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                category TEXT NOT NULL,
                price REAL NOT NULL CHECK(price >= 0),
                stock INTEGER NOT NULL CHECK(stock >= 0),
                created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
            );
            CREATE TABLE IF NOT EXISTS orders (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                customer TEXT NOT NULL,
                total REAL NOT NULL CHECK(total >= 0),
                created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
            );
            CREATE TABLE IF NOT EXISTS order_items (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                order_id INTEGER NOT NULL,
                product_id INTEGER NOT NULL,
                quantity INTEGER NOT NULL CHECK(quantity > 0),
                unit_price REAL NOT NULL CHECK(unit_price >= 0),
                FOREIGN KEY(order_id) REFERENCES orders(id) ON DELETE CASCADE,
                FOREIGN KEY(product_id) REFERENCES products(id)
            );
            CREATE INDEX IF NOT EXISTS idx_products_name ON products(name);
            CREATE INDEX IF NOT EXISTS idx_order_items_order ON order_items(order_id);
        )SQL");
    }

    ~Database() { if (db_) sqlite3_close(db_); }
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    sqlite3* handle() { return db_; }

    void execute(const std::string& sql) {
        char* error = nullptr;
        if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &error) != SQLITE_OK) {
            std::string message = error ? error : sqlite3_errmsg(db_);
            sqlite3_free(error);
            throw std::runtime_error(message);
        }
    }
};

class Statement {
    sqlite3_stmt* stmt_ = nullptr;

public:
    Statement(Database& db, const std::string& sql) {
        if (sqlite3_prepare_v2(db.handle(), sql.c_str(), -1, &stmt_, nullptr) != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(db.handle()));
    }
    ~Statement() { if (stmt_) sqlite3_finalize(stmt_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    sqlite3_stmt* get() { return stmt_; }
    void bindInt(int index, int value) {
        if (sqlite3_bind_int(stmt_, index, value) != SQLITE_OK)
            throw std::runtime_error("Failed to bind integer.");
    }
    void bindDouble(int index, double value) {
        if (sqlite3_bind_double(stmt_, index, value) != SQLITE_OK)
            throw std::runtime_error("Failed to bind number.");
    }
    void bindText(int index, const std::string& value) {
        if (sqlite3_bind_text(stmt_, index, value.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK)
            throw std::runtime_error("Failed to bind text.");
    }
    bool stepRow() {
        int result = sqlite3_step(stmt_);
        if (result == SQLITE_ROW) return true;
        if (result == SQLITE_DONE) return false;
        throw std::runtime_error(sqlite3_errmsg(sqlite3_db_handle(stmt_)));
    }
    void run() {
        int result = sqlite3_step(stmt_);
        if (result != SQLITE_DONE)
            throw std::runtime_error(sqlite3_errmsg(sqlite3_db_handle(stmt_)));
    }
};

struct Product {
    int id{};
    std::string name;
    std::string category;
    double price{};
    int stock{};
};

std::string readText(const std::string& prompt) {
    std::string value;
    std::cout << prompt;
    std::getline(std::cin, value);
    return value;
}

int readInt(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        int value;
        if (std::cin >> value && value >= 0) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        std::cout << "Please enter a valid non-negative whole number.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

double readPrice(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        double value;
        if (std::cin >> value && value >= 0) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        std::cout << "Please enter a valid non-negative price.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

class InventoryManager {
    Database& db_;

    std::vector<Product> fetchProducts(const std::string& sql) {
        Statement query(db_, sql);
        std::vector<Product> products;
        while (query.stepRow()) {
            auto* row = query.get();
            products.push_back({
                sqlite3_column_int(row, 0),
                reinterpret_cast<const char*>(sqlite3_column_text(row, 1)),
                reinterpret_cast<const char*>(sqlite3_column_text(row, 2)),
                sqlite3_column_double(row, 3),
                sqlite3_column_int(row, 4)
            });
        }
        return products;
    }

    void printProducts(const std::vector<Product>& products) {
        if (products.empty()) {
            std::cout << "No products found.\n";
            return;
        }
        std::cout << "\n" << std::left << std::setw(6) << "ID"
                  << std::setw(25) << "Name" << std::setw(18) << "Category"
                  << std::right << std::setw(12) << "Price"
                  << std::setw(10) << "Stock" << "\n";
        std::cout << std::string(71, '-') << "\n";
        for (const auto& p : products) {
            std::cout << std::left << std::setw(6) << p.id
                      << std::setw(25) << p.name.substr(0, 23)
                      << std::setw(18) << p.category.substr(0, 16)
                      << std::right << std::setw(12) << std::fixed << std::setprecision(2) << p.price
                      << std::setw(10) << p.stock << "\n";
        }
    }

public:
    explicit InventoryManager(Database& db) : db_(db) {}

    void addProduct() {
        std::string name = readText("Product name: ");
        std::string category = readText("Category: ");
        if (name.empty() || category.empty()) {
            std::cout << "Name and category cannot be empty.\n";
            return;
        }
        double price = readPrice("Price: ");
        int stock = readInt("Opening stock: ");
        Statement insert(db_, "INSERT INTO products(name, category, price, stock) VALUES(?, ?, ?, ?)");
        insert.bindText(1, name);
        insert.bindText(2, category);
        insert.bindDouble(3, price);
        insert.bindInt(4, stock);
        insert.run();
        std::cout << "Product added. ID: " << sqlite3_last_insert_rowid(db_.handle()) << "\n";
    }

    void listProducts() {
        printProducts(fetchProducts("SELECT id, name, category, price, stock FROM products ORDER BY id"));
    }

    void searchProduct() {
        std::string term = readText("Enter product name to search: ");
        Statement query(db_, "SELECT id, name, category, price, stock FROM products WHERE name LIKE ? ORDER BY name");
        query.bindText(1, "%" + term + "%");
        std::vector<Product> results;
        while (query.stepRow()) {
            auto* r = query.get();
            results.push_back({sqlite3_column_int(r, 0),
                reinterpret_cast<const char*>(sqlite3_column_text(r, 1)),
                reinterpret_cast<const char*>(sqlite3_column_text(r, 2)),
                sqlite3_column_double(r, 3), sqlite3_column_int(r, 4)});
        }
        printProducts(results);
    }

    void updateProduct() {
        int id = readInt("Product ID to update: ");
        std::string name = readText("New product name: ");
        std::string category = readText("New category: ");
        double price = readPrice("New price: ");
        int stock = readInt("New stock quantity: ");
        Statement update(db_, "UPDATE products SET name=?, category=?, price=?, stock=? WHERE id=?");
        update.bindText(1, name);
        update.bindText(2, category);
        update.bindDouble(3, price);
        update.bindInt(4, stock);
        update.bindInt(5, id);
        update.run();
        std::cout << (sqlite3_changes(db_.handle()) ? "Product updated.\n" : "Product ID not found.\n");
    }

    void deleteProduct() {
        int id = readInt("Product ID to delete: ");
        Statement remove(db_, "DELETE FROM products WHERE id=?");
        remove.bindInt(1, id);
        remove.run();
        std::cout << (sqlite3_changes(db_.handle()) ? "Product deleted.\n" :
                      "Product not found or referenced by an order.\n");
    }

    void sortProducts() {
        auto products = fetchProducts("SELECT id, name, category, price, stock FROM products");
        std::cout << "Sort by: 1) Name  2) Price  3) Stock\n";
        int choice = readInt("Choice: ");
        if (choice == 1)
            std::sort(products.begin(), products.end(), [](const Product& a, const Product& b) {
                return a.name < b.name;
            });
        else if (choice == 2)
            std::sort(products.begin(), products.end(), [](const Product& a, const Product& b) {
                return a.price < b.price;
            });
        else if (choice == 3)
            std::sort(products.begin(), products.end(), [](const Product& a, const Product& b) {
                return a.stock < b.stock;
            });
        else {
            std::cout << "Invalid choice.\n";
            return;
        }
        printProducts(products);
    }

    void createOrder() {
        std::string customer = readText("Customer name: ");
        if (customer.empty()) {
            std::cout << "Customer name cannot be empty.\n";
            return;
        }
        int productId = readInt("Product ID: ");
        int quantity = readInt("Quantity: ");
        if (quantity == 0) {
            std::cout << "Quantity must be greater than zero.\n";
            return;
        }

        try {
            db_.execute("BEGIN TRANSACTION");
            Statement find(db_, "SELECT price, stock FROM products WHERE id=?");
            find.bindInt(1, productId);
            if (!find.stepRow()) {
                db_.execute("ROLLBACK");
                std::cout << "Product not found.\n";
                return;
            }
            double price = sqlite3_column_double(find.get(), 0);
            int stock = sqlite3_column_int(find.get(), 1);
            if (stock < quantity) {
                db_.execute("ROLLBACK");
                std::cout << "Insufficient stock. Available: " << stock << "\n";
                return;
            }

            double total = price * quantity;
            Statement order(db_, "INSERT INTO orders(customer, total) VALUES(?, ?)");
            order.bindText(1, customer);
            order.bindDouble(2, total);
            order.run();
            int orderId = static_cast<int>(sqlite3_last_insert_rowid(db_.handle()));

            Statement item(db_, "INSERT INTO order_items(order_id, product_id, quantity, unit_price) VALUES(?, ?, ?, ?)");
            item.bindInt(1, orderId);
            item.bindInt(2, productId);
            item.bindInt(3, quantity);
            item.bindDouble(4, price);
            item.run();

            Statement reduce(db_, "UPDATE products SET stock=stock-? WHERE id=? AND stock>=?");
            reduce.bindInt(1, quantity);
            reduce.bindInt(2, productId);
            reduce.bindInt(3, quantity);
            reduce.run();
            if (sqlite3_changes(db_.handle()) != 1)
                throw std::runtime_error("Stock changed before order could be completed.");

            db_.execute("COMMIT");
            std::cout << "Order #" << orderId << " created. Total: "
                      << std::fixed << std::setprecision(2) << total << "\n";
        } catch (...) {
            try { db_.execute("ROLLBACK"); } catch (...) {}
            throw;
        }
    }

    void orderHistory() {
        Statement query(db_, R"SQL(
            SELECT o.id, o.customer, o.total, o.created_at,
                   p.name, oi.quantity
            FROM orders o
            JOIN order_items oi ON oi.order_id = o.id
            JOIN products p ON p.id = oi.product_id
            ORDER BY o.id DESC
        )SQL");
        std::cout << "\nOrder history:\n";
        while (query.stepRow()) {
            auto* r = query.get();
            std::cout << "Order #" << sqlite3_column_int(r, 0)
                      << " | Customer: " << reinterpret_cast<const char*>(sqlite3_column_text(r, 1))
                      << " | Total: " << std::fixed << std::setprecision(2) << sqlite3_column_double(r, 2)
                      << " | Date: " << reinterpret_cast<const char*>(sqlite3_column_text(r, 3))
                      << " | Item: " << reinterpret_cast<const char*>(sqlite3_column_text(r, 4))
                      << " x " << sqlite3_column_int(r, 5) << "\n";
        }
    }

    void reports() {
        std::cout << "\n--- Sales summary ---\n";
        Statement summary(db_, "SELECT COUNT(*), COALESCE(SUM(total), 0) FROM orders");
        if (summary.stepRow())
            std::cout << "Orders: " << sqlite3_column_int(summary.get(), 0)
                      << " | Revenue: " << std::fixed << std::setprecision(2)
                      << sqlite3_column_double(summary.get(), 1) << "\n";

        std::cout << "\n--- Low stock (5 or fewer) ---\n";
        printProducts(fetchProducts(
            "SELECT id, name, category, price, stock FROM products WHERE stock <= 5 ORDER BY stock"));
    }
};

void showMenu() {
    std::cout << "\n========== INVENTORY & ORDER MANAGEMENT ==========\n"
              << "1. Add product\n"
              << "2. List products\n"
              << "3. Search products\n"
              << "4. Update product\n"
              << "5. Delete product\n"
              << "6. Sort products\n"
              << "7. Create customer order\n"
              << "8. View order history\n"
              << "9. Reports / low-stock products\n"
              << "0. Exit\n";
}

int main() {
    try {
        Database database("inventory.db");
        InventoryManager manager(database);
        while (true) {
            showMenu();
            int choice = readInt("Choose an option: ");
            try {
                switch (choice) {
                    case 1: manager.addProduct(); break;
                    case 2: manager.listProducts(); break;
                    case 3: manager.searchProduct(); break;
                    case 4: manager.updateProduct(); break;
                    case 5: manager.deleteProduct(); break;
                    case 6: manager.sortProducts(); break;
                    case 7: manager.createOrder(); break;
                    case 8: manager.orderHistory(); break;
                    case 9: manager.reports(); break;
                    case 0: std::cout << "Goodbye!\n"; return 0;
                    default: std::cout << "Invalid option. Try again.\n";
                }
            } catch (const std::exception& ex) {
                std::cerr << "Operation failed: " << ex.what() << "\n";
            }
        }
    } catch (const std::exception& ex) {
        std::cerr << "Application error: " << ex.what() << "\n";
        return 1;
    }
}
