#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include <limits>
#include <functional>
#include <cstdlib>
#include <ctime>
#include <map>
#include <mysql.h>
#include <conio.h>

using namespace std;

// ================================================================
// DATABASE TABLES AND COLUMNS
// ================================================================
const string USERS_TABLE = "users";
const string CUSTOMERS_TABLE = "customers";
const string PRODUCTS_TABLE = "products";
const string TICKETS_TABLE = "tickets";
const string SALES_TABLE = "sales";
const string STAFF_TABLE = "staff";
const string TICKET_TYPES_TABLE = "ticket_types";
const string DISCOUNT_TYPES_TABLE = "discount_types";

// ================================================================
// HELPER FUNCTIONS
// ================================================================
string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    if (a == string::npos) return "";
    return s.substr(a, b - a + 1);
}

string escapeSQL(const string& s) {
    string escaped;
    for (char c : s) {
        if (c == '\'') escaped += "''";
        else if (c == '\\') escaped += "\\\\";
        else escaped += c;
    }
    return escaped;
}

string generateID(const string& prefix, int number) {
    stringstream ss;
    ss << prefix << setw(4) << setfill('0') << number;
    return ss.str();
}

string getCurrentDate() {
    time_t now = time(0);
    tm timeinfo;
    localtime_s(&timeinfo, &now);
    stringstream ss;
    ss << (1900 + timeinfo.tm_year) << "-"
        << setw(2) << setfill('0') << (1 + timeinfo.tm_mon) << "-"
        << setw(2) << setfill('0') << timeinfo.tm_mday;
    return ss.str();
}

// ================================================================
// DOMAIN STRUCTS
// ================================================================
struct User {
    string id, username, password, role;
    string customerId, staffId;
    bool isActive;
};

struct Customer {
    string id, name, phone, email, birthdate;
    double totalSpent;
    int loyaltyPoints;
};

struct TicketType {
    string id, name, ageRange, description;
    double price;
    bool isActive;
};

struct DiscountType {
    string id, name, conditions, validDays;
    double percent;
    bool isActive;
};

struct Product {
    string id, name, category, subcategory, supplier;
    int stock, reorderLevel;
    double price;
};

struct Ticket {
    string id, customerId, typeId, discountId, date, purchaseMethod, status;
    string cancellationReason;
    int quantity;
    double priceEach, discountPercent;

    double total() const {
        double subtotal = quantity * priceEach;
        return subtotal * (1.0 - discountPercent / 100.0);
    }
};

struct Sale {
    string id, productId, staffId, date, paymentMethod;
    int quantity;
    double priceEach, discountPercent;

    double total() const {
        double subtotal = quantity * priceEach;
        return subtotal * (1.0 - discountPercent / 100.0);
    }
};

struct Staff {
    string id, name, role, department, phone, email, schedule;
    double salary;
    string hire_Date;
};

// ================================================================
// DATABASE ACCESS LAYER
// ================================================================
class Database {
private:
    MYSQL* connection;
    int qstate;
    MYSQL_ROW row;
    MYSQL_RES* res;

public:
    Database() : connection(nullptr), qstate(0), res(nullptr) {}

    bool connect() {
        connection = mysql_init(nullptr);
        if (!connection) {
            cout << "MySQL initialization failed!" << endl;
            return false;
        }

        connection = mysql_real_connect(
            connection,
            "localhost",
            "root",
            "",
            "aqua_wonderland",
            3306,
            NULL,
            0
        );

        if (connection) {
            cout << "Connected to MySQL\n";
            return true;
        }
        else {
            cout << "MySQL Connection Failed: " << mysql_error(connection) << "\n";
            return false;
        }
    }

    MYSQL* getConnection() { return connection; }

    bool executeQuery(const string& query) {
        qstate = mysql_query(connection, query.c_str());
        if (qstate != 0) {
            cout << "Query Error: " << mysql_error(connection) << endl;
            return false;
        }
        return true;
    }

    int getNextAutoIncrement(const string& tableName, const string& idField, const string& prefix) {
        string query = "SELECT " + idField + " FROM " + tableName +
            " ORDER BY LENGTH(" + idField + ") DESC, " + idField + " DESC LIMIT 1";

        qstate = mysql_query(connection, query.c_str());
        if (qstate != 0) {
            cout << "Query Error in getNextAutoIncrement: " << mysql_error(connection) << endl;
            return 1;
        }

        res = mysql_store_result(connection);
        if (!res) {
            return 1;
        }

        int result = 1;
        if ((row = mysql_fetch_row(res))) {
            if (row[0] != nullptr) {
                string lastId = row[0];

                if (lastId.find(prefix) == 0) {
                    string numStr = lastId.substr(prefix.length());
                    try {
                        int lastNum = stoi(numStr);
                        result = lastNum + 1;
                    }
                    catch (...) {
                        result = 1;
                    }
                }
            }
        }

        mysql_free_result(res);
        return result;
    }

    // ============ USER AUTHENTICATION ============
    User* authenticateUser(const string& username, const string& password) {
        string query = "SELECT user_id, username, password, role, customer_id, staff_id FROM users " +
            string("WHERE username='") + escapeSQL(username) +
            "' AND password='" + escapeSQL(password) + "' AND is_active=1";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                User* user = new User();
                user->id = row[0] ? row[0] : "";
                user->username = row[1] ? row[1] : "";
                user->password = row[2] ? row[2] : "";
                user->role = row[3] ? row[3] : "";
                user->customerId = row[4] ? row[4] : "";
                user->staffId = row[5] ? row[5] : "";
                user->isActive = true;

                string updateQuery = "UPDATE users SET last_login=NOW() WHERE user_id='" +
                    escapeSQL(user->id) + "'";
                executeQuery(updateQuery);

                mysql_free_result(res);
                return user;
            }
            mysql_free_result(res);
        }
        return nullptr;
    }

    bool registerCustomer(const Customer& customer, const string& username, const string& password) {
        executeQuery("START TRANSACTION");

        string custQuery = "INSERT INTO customers (customerId, customerName, customerPhone, customerEmail, birthdate) VALUES ('" +
            escapeSQL(customer.id) + "','" +
            escapeSQL(customer.name) + "','" +
            escapeSQL(customer.phone) + "','" +
            escapeSQL(customer.email) + "','" +
            escapeSQL(customer.birthdate) + "')";

        if (!executeQuery(custQuery)) {
            executeQuery("ROLLBACK");
            return false;
        }

        string userId = generateID("USR-", getNextAutoIncrement(USERS_TABLE, "user_id", "USR-"));
        string userQuery = "INSERT INTO users (user_id, username, password, role, customer_id) VALUES ('" +
            escapeSQL(userId) + "','" +
            escapeSQL(username) + "','" +
            escapeSQL(password) + "','customer','" +
            escapeSQL(customer.id) + "')";

        if (!executeQuery(userQuery)) {
            executeQuery("ROLLBACK");
            return false;
        }

        executeQuery("COMMIT");
        return true;
    }

    // ============ TICKET TYPES MANAGEMENT ============
    vector<TicketType> getAllTicketTypes(bool activeOnly = true) {
        vector<TicketType> types;
        string query = "SELECT type_id, type_name, price, age_range, description, is_active FROM ticket_types";
        if (activeOnly) query += " WHERE is_active=1";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                TicketType tt;
                tt.id = row[0] ? row[0] : "";
                tt.name = row[1] ? row[1] : "";
                tt.price = row[2] ? stod(row[2]) : 0.0;
                tt.ageRange = row[3] ? row[3] : "";
                tt.description = row[4] ? row[4] : "";
                tt.isActive = row[5] ? (strcmp(row[5], "1") == 0) : false;
                types.push_back(tt);
            }
            mysql_free_result(res);
        }
        return types;
    }

    bool addTicketType(const TicketType& tt) {
        string query = "INSERT INTO ticket_types (type_id, type_name, price, age_range, description) VALUES ('" +
            escapeSQL(tt.id) + "','" +
            escapeSQL(tt.name) + "'," +
            to_string(tt.price) + ",'" +
            escapeSQL(tt.ageRange) + "','" +
            escapeSQL(tt.description) + "')";
        return executeQuery(query);
    }

    bool updateTicketType(const TicketType& tt) {
        string query = "UPDATE ticket_types SET type_name='" + escapeSQL(tt.name) +
            "', price=" + to_string(tt.price) +
            ", age_range='" + escapeSQL(tt.ageRange) +
            "', description='" + escapeSQL(tt.description) +
            "', is_active=" + (tt.isActive ? "1" : "0") +
            " WHERE type_id='" + escapeSQL(tt.id) + "'";
        return executeQuery(query);
    }

    bool deleteTicketType(const string& typeId) {
        string checkQuery = "SELECT COUNT(*) FROM tickets WHERE type_id='" + escapeSQL(typeId) + "'";
        if (executeQuery(checkQuery)) {
            res = mysql_store_result(connection);
            row = mysql_fetch_row(res);
            int count = row[0] ? stoi(row[0]) : 0;
            mysql_free_result(res);

            if (count > 0) {
                cout << " Cannot delete. This ticket type is used in " << count << " tickets.\n";
                return false;
            }
        }

        string query = "DELETE FROM ticket_types WHERE type_id='" + escapeSQL(typeId) + "'";
        return executeQuery(query);
    }

    // ============ DISCOUNT TYPES MANAGEMENT ============
    vector<DiscountType> getAllDiscountTypes(bool activeOnly = true) {
        vector<DiscountType> discounts;
        string query = "SELECT discount_id, discount_name, discount_percent, conditions, valid_days, is_active FROM discount_types";
        if (activeOnly) query += " WHERE is_active=1";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                DiscountType dt;
                dt.id = row[0] ? row[0] : "";
                dt.name = row[1] ? row[1] : "";
                dt.percent = row[2] ? stod(row[2]) : 0.0;
                dt.conditions = row[3] ? row[3] : "";
                dt.validDays = row[4] ? row[4] : "";
                dt.isActive = row[5] ? (strcmp(row[5], "1") == 0) : false;
                discounts.push_back(dt);
            }
            mysql_free_result(res);
        }
        return discounts;
    }

    bool addDiscountType(const DiscountType& dt) {
        string query = "INSERT INTO discount_types (discount_id, discount_name, discount_percent, conditions, valid_days) VALUES ('" +
            escapeSQL(dt.id) + "','" +
            escapeSQL(dt.name) + "'," +
            to_string(dt.percent) + ",'" +
            escapeSQL(dt.conditions) + "','" +
            escapeSQL(dt.validDays) + "')";
        return executeQuery(query);
    }

    // ============ SEARCH FUNCTIONS ============
    vector<Ticket> searchTicketsByCustomerName(const string& customerName) {
        vector<Ticket> tickets;
        string query = "SELECT t.ticketId, t.customerId, t.type_id, t.discount_id, t.quantity, "
            "t.priceEach, t.discountPercent, t.date, t.status "
            "FROM tickets t "
            "JOIN customers c ON t.customerId = c.customerId "
            "WHERE c.customerName LIKE '%" + escapeSQL(customerName) + "%'";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                Ticket t;
                t.id = row[0] ? row[0] : "";
                t.customerId = row[1] ? row[1] : "";
                t.typeId = row[2] ? row[2] : "";
                t.discountId = row[3] ? row[3] : "";
                t.quantity = row[4] ? stoi(row[4]) : 0;
                t.priceEach = row[5] ? stod(row[5]) : 0.0;
                t.discountPercent = row[6] ? stod(row[6]) : 0.0;
                t.date = row[7] ? row[7] : "";
                t.status = row[8] ? row[8] : "";
                tickets.push_back(t);
            }
            mysql_free_result(res);
        }
        return tickets;
    }

    vector<Ticket> searchTicketsByDateRange(const string& startDate, const string& endDate) {
        vector<Ticket> tickets;
        string query = "SELECT ticketId, customerId, type_id, discount_id, quantity, "
            "priceEach, discountPercent, date, status "
            "FROM tickets WHERE date BETWEEN '" + escapeSQL(startDate) +
            "' AND '" + escapeSQL(endDate) + "'";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                Ticket t;
                t.id = row[0] ? row[0] : "";
                t.customerId = row[1] ? row[1] : "";
                t.typeId = row[2] ? row[2] : "";
                t.discountId = row[3] ? row[3] : "";
                t.quantity = row[4] ? stoi(row[4]) : 0;
                t.priceEach = row[5] ? stod(row[5]) : 0.0;
                t.discountPercent = row[6] ? stod(row[6]) : 0.0;
                t.date = row[7] ? row[7] : "";
                t.status = row[8] ? row[8] : "";
                tickets.push_back(t);
            }
            mysql_free_result(res);
        }
        return tickets;
    }

    vector<Product> searchProducts(const string& keyword, const string& category = "") {
        vector<Product> products;
        string query = "SELECT productId, productName, stock, productPrice, category, subcategory "
            "FROM products WHERE (productName LIKE '%" + escapeSQL(keyword) + "%' "
            "OR category LIKE '%" + escapeSQL(keyword) + "%' "
            "OR subcategory LIKE '%" + escapeSQL(keyword) + "%')";

        if (!category.empty()) {
            query += " AND category='" + escapeSQL(category) + "'";
        }

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                Product p;
                p.id = row[0] ? row[0] : "";
                p.name = row[1] ? row[1] : "";
                p.stock = row[2] ? stoi(row[2]) : 0;
                p.price = row[3] ? stod(row[3]) : 0.0;
                p.category = row[4] ? row[4] : "";
                p.subcategory = row[5] ? row[5] : "";
                products.push_back(p);
            }
            mysql_free_result(res);
        }
        return products;
    }

    // ============ DELETE FUNCTIONS ============
    bool cancelTicket(const string& ticketId, const string& reason = "") {
        string query = "UPDATE tickets SET status='cancelled', cancellation_date=CURDATE(), "
            "cancellation_reason='" + escapeSQL(reason) + "' "
            "WHERE ticketId='" + escapeSQL(ticketId) + "'";
        return executeQuery(query);
    }

    bool deleteProduct(const string& productId) {
        string checkQuery = "SELECT COUNT(*) FROM sales WHERE productId='" + escapeSQL(productId) + "'";
        if (executeQuery(checkQuery)) {
            res = mysql_store_result(connection);
            row = mysql_fetch_row(res);
            int count = row[0] ? stoi(row[0]) : 0;
            mysql_free_result(res);

            if (count > 0) {
                cout << " Cannot delete. This product has " << count << " sales records.\n";
                cout << " Use deactivate instead by setting stock to 0.\n";
                return false;
            }
        }

        string query = "DELETE FROM products WHERE productId='" + escapeSQL(productId) + "'";
        return executeQuery(query);
    }

    bool deleteSale(const string& saleId) {
        string getQuery = "SELECT productId, quantity FROM sales WHERE saleId='" + escapeSQL(saleId) + "'";
        if (executeQuery(getQuery)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                string productId = row[0] ? row[0] : "";
                int quantity = row[1] ? stoi(row[1]) : 0;
                mysql_free_result(res);

                string restoreQuery = "UPDATE products SET stock = stock + " + to_string(quantity) +
                    " WHERE productId='" + escapeSQL(productId) + "'";
                if (!executeQuery(restoreQuery)) return false;
            }
        }

        string query = "DELETE FROM sales WHERE saleId='" + escapeSQL(saleId) + "'";
        return executeQuery(query);
    }

    // ============ REPORT FUNCTIONS ============
    map<string, double> getDailyRevenue(int days = 7) {
        map<string, double> revenue;

        string ticketQuery = "SELECT date, SUM(total_amount) FROM tickets "
            "WHERE date >= DATE_SUB(CURDATE(), INTERVAL " + to_string(days) + " DAY) "
            "AND status != 'cancelled' "
            "GROUP BY date ORDER BY date";

        if (executeQuery(ticketQuery)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                string date = row[0] ? row[0] : "";
                double amount = row[1] ? stod(row[1]) : 0.0;
                revenue[date + " (Tickets)"] = amount;
            }
            mysql_free_result(res);
        }

        string salesQuery = "SELECT sale_date, SUM(total_amount) FROM sales "
            "WHERE sale_date >= DATE_SUB(CURDATE(), INTERVAL " + to_string(days) + " DAY) "
            "GROUP BY sale_date ORDER BY sale_date";

        if (executeQuery(salesQuery)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                string date = row[0] ? row[0] : "";
                double amount = row[1] ? stod(row[1]) : 0.0;
                revenue[date + " (Food & Drink)"] = amount;
            }
            mysql_free_result(res);
        }

        return revenue;
    }

    vector<pair<string, int>> getTopSellingProducts(int limit = 5) {
        vector<pair<string, int>> topProducts;
        string query = "SELECT p.productName, SUM(s.quantity) as total_qty "
            "FROM sales s JOIN products p ON s.productId = p.productId "
            "GROUP BY p.productId ORDER BY total_qty DESC LIMIT " + to_string(limit);

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                string name = row[0] ? row[0] : "";
                int qty = row[1] ? stoi(row[1]) : 0;
                topProducts.push_back({ name, qty });
            }
            mysql_free_result(res);
        }
        return topProducts;
    }

    // ============ ORIGINAL FUNCTIONS ============
    vector<Customer> getAllCustomers() {
        vector<Customer> customers;
        string query = "SELECT customerId, customerName, customerPhone, customerEmail, birthdate, total_spent FROM customers";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                Customer c;
                c.id = row[0] ? row[0] : "";
                c.name = row[1] ? row[1] : "";
                c.phone = row[2] ? row[2] : "";
                c.email = row[3] ? row[3] : "";
                c.birthdate = row[4] ? row[4] : "";
                c.totalSpent = row[5] ? stod(row[5]) : 0.0;
                customers.push_back(c);
            }
            mysql_free_result(res);
        }
        return customers;
    }

    vector<Product> getAllProducts() {
        vector<Product> products;
        string query = "SELECT productId, productName, stock, productPrice, category, subcategory FROM products";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                Product p;
                p.id = row[0] ? row[0] : "";
                p.name = row[1] ? row[1] : "";
                p.stock = row[2] ? stoi(row[2]) : 0;
                p.price = row[3] ? stod(row[3]) : 0.0;
                p.category = row[4] ? row[4] : "";
                p.subcategory = row[5] ? row[5] : "";
                products.push_back(p);
            }
            mysql_free_result(res);
        }
        return products;
    }

    vector<Ticket> getAllTickets() {
        vector<Ticket> tickets;
        string query = "SELECT ticketId, customerId, type_id, discount_id, quantity, priceEach, discountPercent, date, status FROM tickets";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                Ticket t;
                t.id = row[0] ? row[0] : "";
                t.customerId = row[1] ? row[1] : "";
                t.typeId = row[2] ? row[2] : "";
                t.discountId = row[3] ? row[3] : "";
                t.quantity = row[4] ? stoi(row[4]) : 0;
                t.priceEach = row[5] ? stod(row[5]) : 0.0;
                t.discountPercent = row[6] ? stod(row[6]) : 0.0;
                t.date = row[7] ? row[7] : "";
                t.status = row[8] ? row[8] : "";
                tickets.push_back(t);
            }
            mysql_free_result(res);
        }
        return tickets;
    }

    vector<Sale> getAllSales() {
        vector<Sale> sales;
        string query = "SELECT saleId, productId, staffId, quantity, priceEach, discountPercent, sale_date, payment_method FROM sales";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                Sale s;
                s.id = row[0] ? row[0] : "";
                s.productId = row[1] ? row[1] : "";
                s.staffId = row[2] ? row[2] : "";
                s.quantity = row[3] ? stoi(row[3]) : 0;
                s.priceEach = row[4] ? stod(row[4]) : 0.0;
                s.discountPercent = row[5] ? stod(row[5]) : 0.0;
                s.date = row[6] ? row[6] : "";
                s.paymentMethod = row[7] ? row[7] : "";
                sales.push_back(s);
            }
            mysql_free_result(res);
        }
        return sales;
    }

    vector<Staff> getAllStaff() {
        vector<Staff> staffList;
        string query = "SELECT staffId, staffName, role, department, staffPhone, staffEmail, schedule FROM staff";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                Staff s;
                s.id = row[0] ? row[0] : "";
                s.name = row[1] ? row[1] : "";
                s.role = row[2] ? row[2] : "";
                s.department = row[3] ? row[3] : "";
                s.phone = row[4] ? row[4] : "";
                s.email = row[5] ? row[5] : "";
                s.schedule = row[6] ? row[6] : "";
                staffList.push_back(s);
            }
            mysql_free_result(res);
        }
        return staffList;
    }

    bool addCustomer(const Customer& customer) {
        string query = "INSERT INTO customers (customerId, customerName, customerPhone, customerEmail, birthdate) VALUES ('" +
            escapeSQL(customer.id) + "','" +
            escapeSQL(customer.name) + "','" +
            escapeSQL(customer.phone) + "','" +
            escapeSQL(customer.email) + "','" +
            escapeSQL(customer.birthdate) + "')";
        return executeQuery(query);
    }

    bool addProduct(const Product& product) {
        string query = "INSERT INTO products (productId, productName, stock, productPrice, category, subcategory) VALUES ('" +
            escapeSQL(product.id) + "','" +
            escapeSQL(product.name) + "'," +
            to_string(product.stock) + "," +
            to_string(product.price) + ",'" +
            escapeSQL(product.category) + "','" +
            escapeSQL(product.subcategory) + "')";
        return executeQuery(query);
    }

    bool addTicket(const Ticket& ticket) {
        string query = "INSERT INTO tickets (ticketId, customerId, type_id, discount_id, quantity, date, priceEach, discountPercent, status) VALUES ('" +
            escapeSQL(ticket.id) + "','" +
            escapeSQL(ticket.customerId) + "','" +
            escapeSQL(ticket.typeId) + "','" +
            escapeSQL(ticket.discountId) + "'," +
            to_string(ticket.quantity) + ",'" +
            escapeSQL(ticket.date) + "'," +
            to_string(ticket.priceEach) + "," +
            to_string(ticket.discountPercent) + ",'" +
            escapeSQL(ticket.status) + "')";

        if (executeQuery(query)) {
            string updateQuery = "UPDATE customers SET total_spent = total_spent + " +
                to_string(ticket.total()) +
                " WHERE customerId='" + escapeSQL(ticket.customerId) + "'";
            return executeQuery(updateQuery);
        }
        return false;
    }

    bool addSale(const Sale& sale) {
        string checkQuery = "SELECT stock FROM products WHERE productId='" + escapeSQL(sale.productId) + "'";
        if (executeQuery(checkQuery)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                int currentStock = stoi(row[0]);
                mysql_free_result(res);

                if (currentStock < sale.quantity) {
                    cout << " Insufficient stock. Available: " << currentStock << endl;
                    return false;
                }

                string insertQuery = "INSERT INTO sales (saleId, productId, staffId, sale_date, quantity, priceEach, discountPercent, payment_method) VALUES ('" +
                    escapeSQL(sale.id) + "','" +
                    escapeSQL(sale.productId) + "','" +
                    escapeSQL(sale.staffId) + "','" +
                    escapeSQL(sale.date) + "'," +
                    to_string(sale.quantity) + "," +
                    to_string(sale.priceEach) + "," +
                    to_string(sale.discountPercent) + ",'" +
                    escapeSQL(sale.paymentMethod) + "')";

                if (executeQuery(insertQuery)) {
                    string updateQuery = "UPDATE products SET stock = stock - " + to_string(sale.quantity) +
                        " WHERE productId='" + escapeSQL(sale.productId) + "'";
                    return executeQuery(updateQuery);
                }
            }
            else {
                mysql_free_result(res);
                cout << " Product not found." << endl;
                return false;
            }
        }
        return false;
    }

    bool addStaff(const Staff& staff) {
        string query = "INSERT INTO staff (staffId, staffName, role, department, staffPhone, staffEmail, schedule) VALUES ('" +
            escapeSQL(staff.id) + "','" +
            escapeSQL(staff.name) + "','" +
            escapeSQL(staff.role) + "','" +
            escapeSQL(staff.department) + "','" +
            escapeSQL(staff.phone) + "','" +
            escapeSQL(staff.email) + "','" +
            escapeSQL(staff.schedule) + "')";
        return executeQuery(query);
    }

    bool updateProductStock(const string& productId, int newStock) {
        string query = "UPDATE products SET stock = " + to_string(newStock) +
            " WHERE productId = '" + escapeSQL(productId) + "'";
        return executeQuery(query);
    }

    Customer* findCustomerById(const string& id) {
        string query = "SELECT customerId, customerName, customerPhone, customerEmail, birthdate, total_spent FROM customers WHERE customerId='" +
            escapeSQL(id) + "'";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                Customer* c = new Customer();
                c->id = row[0] ? row[0] : "";
                c->name = row[1] ? row[1] : "";
                c->phone = row[2] ? row[2] : "";
                c->email = row[3] ? row[3] : "";
                c->birthdate = row[4] ? row[4] : "";
                c->totalSpent = row[5] ? stod(row[5]) : 0.0;
                mysql_free_result(res);
                return c;
            }
            mysql_free_result(res);
        }
        return nullptr;
    }

    Product* findProductById(const string& id) {
        string query = "SELECT productId, productName, stock, productPrice, category, subcategory FROM products WHERE productId='" +
            escapeSQL(id) + "'";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                Product* p = new Product();
                p->id = row[0] ? row[0] : "";
                p->name = row[1] ? row[1] : "";
                p->stock = row[2] ? stoi(row[2]) : 0;
                p->price = row[3] ? stod(row[3]) : 0.0;
                p->category = row[4] ? row[4] : "";
                p->subcategory = row[5] ? row[5] : "";
                mysql_free_result(res);
                return p;
            }
            mysql_free_result(res);
        }
        return nullptr;
    }

    TicketType* getTicketTypeById(const string& typeId) {
        string query = "SELECT type_id, type_name, price, age_range, description FROM ticket_types WHERE type_id='" +
            escapeSQL(typeId) + "' AND is_active=1";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                TicketType* tt = new TicketType();
                tt->id = row[0] ? row[0] : "";
                tt->name = row[1] ? row[1] : "";
                tt->price = row[2] ? stod(row[2]) : 0.0;
                tt->ageRange = row[3] ? row[3] : "";
                tt->description = row[4] ? row[4] : "";
                tt->isActive = true;
                mysql_free_result(res);
                return tt;
            }
            mysql_free_result(res);
        }
        return nullptr;
    }

    DiscountType* getDiscountTypeById(const string& discountId) {
        string query = "SELECT discount_id, discount_name, discount_percent, conditions FROM discount_types WHERE discount_id='" +
            escapeSQL(discountId) + "' AND is_active=1";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                DiscountType* dt = new DiscountType();
                dt->id = row[0] ? row[0] : "";
                dt->name = row[1] ? row[1] : "";
                dt->percent = row[2] ? stod(row[2]) : 0.0;
                dt->conditions = row[3] ? row[3] : "";
                dt->isActive = true;
                mysql_free_result(res);
                return dt;
            }
            mysql_free_result(res);
        }
        return nullptr;
    }

    void close() {
        if (connection) {
            mysql_close(connection);
            connection = nullptr;
        }
    }

    // ============ PRODUCT STOCK MANAGEMENT ============
    bool addProductStock(const string& productId, int addQty, const string& supplier = "") {
        // Update stock and optionally supplier
        string query = "UPDATE products SET stock = stock + " + to_string(addQty);
        if (!supplier.empty()) {
            query += ", supplier='" + escapeSQL(supplier) + "'";
        }
        query += " WHERE productId='" + escapeSQL(productId) + "'";
        return executeQuery(query);
    }

    Staff* findStaffById(const string& id) {
        string query = "SELECT staffId, staffName, role, department, staffPhone, staffEmail, schedule, salary, hire_Date FROM staff WHERE staffId='" +
            escapeSQL(id) + "'";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                Staff* s = new Staff();
                s->id = row[0] ? row[0] : "";
                s->name = row[1] ? row[1] : "";
                s->role = row[2] ? row[2] : "";
                s->department = row[3] ? row[3] : "";
                s->phone = row[4] ? row[4] : "";
                s->email = row[5] ? row[5] : "";
                s->schedule = row[6] ? row[6] : "";
                s->salary = row[7] ? stod(row[7]) : 0.0;
                s->hire_Date = row[8] ? row[8] : "";
                mysql_free_result(res);
                return s;
            }
            mysql_free_result(res);
        }
        return nullptr;
    }

    // ============ STAFF MANAGEMENT ============
    bool updateStaff(const Staff& staff) {
        string query = "UPDATE staff SET "
            "staffName='" + escapeSQL(staff.name) +
            "', role='" + escapeSQL(staff.role) +
            "', department='" + escapeSQL(staff.department) +
            "', staffPhone='" + escapeSQL(staff.phone) +
            "', staffEmail='" + escapeSQL(staff.email) +
            "', salary=" + to_string(staff.salary) +
            " WHERE staffId='" + escapeSQL(staff.id) + "'";
        return executeQuery(query);
    }

    // ============ STAFF USER ACCOUNT CREATION ============
    bool createStaffUserAccount(const string& staffId, const string& username, const string& password) {
        // Check if a user account already exists for this staff
        string checkQuery = "SELECT COUNT(*) FROM users WHERE staff_id='" + escapeSQL(staffId) + "'";
        if (executeQuery(checkQuery)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                int count = row[0] ? stoi(row[0]) : 0;
                mysql_free_result(res);
                if (count > 0) {
                    cout << "A user account already exists for this staff member.\n";
                    return false;
                }
            }
            else {
                mysql_free_result(res);
            }
        }

        // Check if username is already taken
        string userCheckQuery = "SELECT COUNT(*) FROM users WHERE username='" + escapeSQL(username) + "'";
        if (executeQuery(userCheckQuery)) {
            res = mysql_store_result(connection);
            if ((row = mysql_fetch_row(res))) {
                int count = row[0] ? stoi(row[0]) : 0;
                mysql_free_result(res);
                if (count > 0) {
                    cout << "Username is already taken.\n";
                    return false;
                }
            }
            else {
                mysql_free_result(res);
            }
        }

        string userId = generateID("USR-", getNextAutoIncrement(USERS_TABLE, "user_id", "USR-"));
        string insertQuery = "INSERT INTO users (user_id, username, password, role, staff_id, is_active) VALUES ('" +
            escapeSQL(userId) + "','" +
            escapeSQL(username) + "','" +
            escapeSQL(password) + "','staff','" +
            escapeSQL(staffId) + "',1)";
        return executeQuery(insertQuery);
    }

    // ============ MISSING FUNCTIONS ============
    vector<Ticket> getTicketsByCustomerId(const string& customerId) {
        vector<Ticket> tickets;
        string query = "SELECT ticketId, customerId, type_id, discount_id, quantity, priceEach, discountPercent, date, status FROM tickets WHERE customerId='" +
            escapeSQL(customerId) + "'";

        if (executeQuery(query)) {
            res = mysql_store_result(connection);
            while ((row = mysql_fetch_row(res))) {
                Ticket t;
                t.id = row[0] ? row[0] : "";
                t.customerId = row[1] ? row[1] : "";
                t.typeId = row[2] ? row[2] : "";
                t.discountId = row[3] ? row[3] : "";
                t.quantity = row[4] ? stoi(row[4]) : 0;
                t.priceEach = row[5] ? stod(row[5]) : 0.0;
                t.discountPercent = row[6] ? stod(row[6]) : 0.0;
                t.date = row[7] ? row[7] : "";
                t.status = row[8] ? row[8] : "";
                tickets.push_back(t);
            }
            mysql_free_result(res);
        }
        return tickets;
    }

    TicketType* findTicketTypeById(const string& typeId) {
        return getTicketTypeById(typeId);
    }
};

// ================================================================
// APPLICATION STATE WITH SESSION
// ================================================================
struct AppState {
    Database db;
    User* currentUser = nullptr;

    void logout() {
        if (currentUser) {
            delete currentUser;
            currentUser = nullptr;
        }
    }

    bool login(const string& username, const string& password) {
        currentUser = db.authenticateUser(username, password);
        return currentUser != nullptr;
    }

    bool registerCustomer(const Customer& customer, const string& username, const string& password) {
        return db.registerCustomer(customer, username, password);
    }

    vector<TicketType> getAllTicketTypes(bool activeOnly = true) {
        return db.getAllTicketTypes(activeOnly);
    }

    vector<DiscountType> getAllDiscountTypes(bool activeOnly = true) {
        return db.getAllDiscountTypes(activeOnly);
    }

    vector<Ticket> searchTicketsByCustomerName(const string& name) {
        return db.searchTicketsByCustomerName(name);
    }

    vector<Ticket> searchTicketsByDateRange(const string& start, const string& end) {
        return db.searchTicketsByDateRange(start, end);
    }

    vector<Product> searchProducts(const string& keyword, const string& category = "") {
        return db.searchProducts(keyword, category);
    }

    bool cancelTicket(const string& ticketId, const string& reason = "") {
        return db.cancelTicket(ticketId, reason);
    }

    bool deleteProduct(const string& productId) {
        return db.deleteProduct(productId);
    }

    bool deleteSale(const string& saleId) {
        return db.deleteSale(saleId);
    }

    map<string, double> getDailyRevenue(int days = 7) {
        return db.getDailyRevenue(days);
    }

    vector<pair<string, int>> getTopSellingProducts(int limit = 5) {
        return db.getTopSellingProducts(limit);
    }

    vector<Customer> getAllCustomers() { return db.getAllCustomers(); }
    vector<Product> getAllProducts() { return db.getAllProducts(); }
    vector<Ticket> getAllTickets() { return db.getAllTickets(); }
    vector<Sale> getAllSales() { return db.getAllSales(); }
    vector<Staff> getAllStaff() { return db.getAllStaff(); }

    Product* findProductById(const string& id) { return db.findProductById(id); }
    Customer* findCustomerById(const string& id) { return db.findCustomerById(id); }
    TicketType* getTicketTypeById(const string& id) { return db.getTicketTypeById(id); }
    TicketType* findTicketTypeById(const string& id) { return db.findTicketTypeById(id); }
    DiscountType* getDiscountTypeById(const string& id) { return db.getDiscountTypeById(id); }
    bool addProductStock(const string& productId, int addQty, const string& supplier = "") { return db.addProductStock(productId, addQty, supplier); }
    Staff* findStaffById(const string& id) { return db.findStaffById(id); }
    bool createStaffUserAccount(const string& staffId, const string& username, const string& password) {
        return db.createStaffUserAccount(staffId, username, password);
    }
    vector<Ticket> getTicketsByCustomerId(const string& customerId) { return db.getTicketsByCustomerId(customerId); }
};

// ================================================================
// UI HELPER FUNCTIONS
// ================================================================
void printLine(int length = 80, char ch = '-') {
    cout << string(length, ch) << endl;
}

void printDoubleLine(int length = 80) {
    cout << string(length, '=') << endl;
}

void printHeader(const string& title, int width = 80) {
    printDoubleLine(width);
    int padding = (width - title.length()) / 2;
    cout << string(padding, ' ') << title << endl;
    printDoubleLine(width);
}

void printSubHeader(const string& title, int width = 80) {
    cout << "\n";
    printLine(width);
    cout << "  " << title << endl;
    printLine(width);
}

void printBox(const string& message, int width = 60) {
    printLine(width, '*');
    cout << "* " << left << setw(width - 4) << message << " *" << endl;
    printLine(width, '*');
}

void printSuccess(const string& message) {
    cout << "\n[SUCCESS] " << message << endl;
}

void printError(const string& message) {
    cout << "\n[ERROR] " << message << endl;
}

void printWarning(const string& message) {
    cout << "\n[WARNING] " << message << endl;
}

void printInfo(const string& message) {
    cout << "\n[INFO] " << message << endl;
}

void pressEnterToContinue() {
    cout << "\n";
    printLine(80, '-');
    cout << "Press Enter to continue...";
    cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    cin.get();
}

string inputLine(const string& prompt) {
    cout << "  " << prompt;
    string line;
    getline(cin, line);
    return trim(line);
}

int inputInt(const string& prompt) {
    while (true) {
        cout << "  " << prompt;
        string s;
        getline(cin, s);
        try { return stoi(s); }
        catch (...) { printError("Invalid integer. Try again."); }
    }
}

double inputDouble(const string& prompt) {
    while (true) {
        cout << "  " << prompt;
        string s;
        getline(cin, s);
        try { return stod(s); }
        catch (...) { printError("Invalid number. Try again."); }
    }
}

// ================================================================
// INPUT VALIDATION FUNCTIONS
// ================================================================
bool isValidEmail(const string& email) {
    size_t atPos = email.find('@');
    size_t dotPos = email.find('.', atPos);
    return (atPos != string::npos && dotPos != string::npos && dotPos > atPos + 1);
}

bool isValidPhone(const string& phone) {
    if (phone.empty()) return true;
    for (char c : phone) {
        if (!isdigit(c) && c != '-' && c != '+' && c != ' ' && c != '(' && c != ')') {
            return false;
        }
    }
    return phone.length() >= 7;
}

bool isValidDate(const string& date) {
    if (date.length() != 10) return false;
    if (date[4] != '-' || date[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!isdigit(date[i])) return false;
    }
    int year = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day = stoi(date.substr(8, 2));
    return (year >= 2020 && year <= 2030 && month >= 1 && month <= 12 && day >= 1 && day <= 31);
}

// ================================================================
// GRAPH FUNCTIONS
// ================================================================
void drawBarChart(const string& title, const map<string, double>& data, int width = 60) {
    printSubHeader(title, 90);

    if (data.empty()) {
        printInfo("No data available.");
        return;
    }

    double maxVal = 0;
    for (auto& item : data) {
        if (item.second > maxVal) maxVal = item.second;
    }
    if (maxVal <= 0) maxVal = 1;

    cout << "\n";
    cout << "  " << left << setw(30) << "Date/Category"
        << left << setw(15) << "Revenue (RM)"
        << "  Visual" << endl;
    printLine(90);

    for (auto& item : data) {
        int barLength = static_cast<int>((item.second / maxVal) * width);

        cout << "  " << left << setw(30) << item.first
            << right << setw(12) << fixed << setprecision(2) << item.second << "   "
            << string(barLength, '=') << endl;
    }

    printLine(90);
}

void drawProductChart(const string& title, const vector<pair<string, int>>& data, int width = 50) {
    printSubHeader(title, 90);

    if (data.empty()) {
        printInfo("No sales data available.");
        return;
    }

    int maxQty = 0;
    for (auto& item : data) {
        if (item.second > maxQty) maxQty = item.second;
    }
    if (maxQty <= 0) maxQty = 1;

    cout << "\n  " << left << setw(5) << "Rank"
        << left << setw(30) << "Product Name"
        << right << setw(10) << "Quantity"
        << "  Visual" << endl;
    printLine(90);

    int rank = 1;
    for (auto& item : data) {
        int barLength = static_cast<int>((double(item.second) / maxQty) * width);

        cout << "  " << left << setw(5) << rank
            << left << setw(30) << item.first
            << right << setw(10) << item.second << "  "
            << string(barLength, '#') << endl;
        rank++;
    }

    printLine(90);
}

void printTable(const vector<string>& headers, const vector<vector<string>>& rows, int cellWidth = 15) {
    // Calculate total width
    int totalWidth = headers.size() * (cellWidth + 3) + 1;

    // Print top border
    printLine(totalWidth);

    // Print headers
    cout << "  ";
    for (const auto& header : headers) {
        cout << left << setw(cellWidth) << header << " | ";
    }
    cout << endl;
    printLine(totalWidth);

    // Print rows
    for (const auto& row : rows) {
        cout << "  ";
        for (size_t i = 0; i < row.size() && i < headers.size(); i++) {
            cout << left << setw(cellWidth) << row[i] << " | ";
        }
        cout << endl;
    }

    // Print bottom border
    printLine(totalWidth);
}

void drawHorizontalBar(const string& label, double value, double maxValue, int width = 40) {
    int barLength = static_cast<int>((value / maxValue) * width);
    cout << left << setw(20) << label
        << " [" << string(barLength, '=') << string(width - barLength, ' ') << "] "
        << fixed << setprecision(2) << value << endl;
}

// ================================================================
// FUNCTION PROTOTYPES
// ================================================================
void adminMainMenu(AppState& app);
void adminTicketingMenu(AppState& app);
void adminFoodDrinkMenu(AppState& app);
void adminInventoryMenu(AppState& app);
void adminStaffMenu(AppState& app);
void adminTicketTypeManagement(AppState& app);
void adminSearchMenu(AppState& app);
void adminDeleteMenu(AppState& app);
void adminCustomerManagement(AppState& app);
void reportMenu(AppState& app);
void customerMainMenu(AppState& app);
void customerTicketMenu(AppState& app);
void customerProductSearch(AppState& app);
User* loginMenu(AppState& app);

// ================================================================
// LOGIN & REGISTRATION MENUS
// ================================================================
User* loginMenu(AppState& app) {
    while (true) {
        system("cls");
        printHeader("AQUA WONDERLAND MANAGEMENT SYSTEM", 80);
        cout << "\n";
        printSubHeader("LOGIN MENU", 80);

        cout << "\n  1. Admin Login" << endl;
        cout << "  2. Customer Login" << endl;
        cout << "  3. Customer Registration" << endl;
        cout << "  4. Exit" << endl;

        string choice = inputLine("\nSelect option [1-4]: ");

        if (choice == "1" || choice == "2") {
            cout << "\n";
            printLine(80);
            string username = inputLine("Username: ");
            string password = inputLine("Password: ");

            if (app.login(username, password)) {
                printSuccess("Login successful! Welcome, " + app.currentUser->username);
                pressEnterToContinue();
                return app.currentUser;
            }
            else {
                printError("Invalid username or password!");
                pressEnterToContinue();
            }
        }
        else if (choice == "3") {
            Customer newCust;
            string username, password;

            system("cls");
            printHeader("CUSTOMER REGISTRATION", 80);

            int nextNum = app.db.getNextAutoIncrement(CUSTOMERS_TABLE, "customerId", "CUST-");
            newCust.id = generateID("CUST-", nextNum);

            printInfo("Generated Customer ID: " + newCust.id);
            cout << "\n";

            while (true) {
                username = inputLine("Choose Username: ");
                if (!username.empty()) break;
                printError("Username is required!");
            }

            while (true) {
                password = inputLine("Choose Password: ");
                if (!password.empty()) break;
                printError("Password is required!");
            }

            while (true) {
                newCust.name = inputLine("Full Name: ");
                if (!newCust.name.empty()) break;
                printError("Name is required!");
            }

            while (true) {
                newCust.email = inputLine("Email: ");
                if (isValidEmail(newCust.email)) break;
                printError("Invalid email format!");
            }

            newCust.phone = inputLine("Phone: ");
            newCust.birthdate = inputLine("Birthdate (YYYY-MM-DD): ");

            if (app.registerCustomer(newCust, username, password)) {
                printSuccess("Registration successful! You can now login.");
                pressEnterToContinue();
            }
            else {
                printError("Registration failed. Username might be taken.");
                pressEnterToContinue();
            }
        }
        else if (choice == "4") {
            return nullptr;
        }
        else {
            printError("Invalid choice! Please select 1-4.");
            pressEnterToContinue();
        }
    }
}

// ================================================================
// ADMIN TICKETING MENU
// ================================================================
void adminTicketingMenu(AppState& app) {
    while (true) {
        system("cls");
        cout << "\n=== ADMIN: TICKETING & RESERVATION ==============\n";
        cout << "1. Create New Ticket\n";
        cout << "2. View All Tickets\n";
        cout << "3. Search Tickets\n";
        cout << "4. Cancel Ticket\n";
        cout << "5. View Customers\n";
        cout << "6. Add New Customer\n";
        cout << "7. Back to Admin Menu\n";
        cout << "==================================================\n";
        cout << "Choose: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            Ticket t;
            int nextNum = app.db.getNextAutoIncrement(TICKETS_TABLE, "ticketId", "TICK-");
            t.id = generateID("TICK-", nextNum);

            cout << "\n=== CREATE NEW TICKET ===\n";
            cout << "Generated Ticket ID: " << t.id << endl;

            vector<Customer> customers = app.getAllCustomers();
            if (customers.empty()) {
                cout << "No customers found. Please add a customer first.\n";
                pressEnterToContinue();
                continue;
            }

            cout << "\n--- Select Customer ---\n";
            for (int i = 0; i < customers.size(); i++) {
                cout << i + 1 << ". " << customers[i].name << " (" << customers[i].id << ")\n";
            }

            int custChoice = inputInt("\nSelect customer (number): ") - 1;
            if (custChoice < 0 || custChoice >= customers.size()) {
                cout << "Invalid selection!\n";
                pressEnterToContinue();
                continue;
            }
            t.customerId = customers[custChoice].id;

            vector<TicketType> types = app.getAllTicketTypes(true);
            cout << "\n--- Select Ticket Type ---\n";
            for (int i = 0; i < types.size(); i++) {
                cout << i + 1 << ". " << types[i].name << " - RM "
                    << fixed << setprecision(2) << types[i].price
                    << " (" << types[i].ageRange << ")\n";
            }

            int typeChoice = inputInt("\nSelect ticket type (number): ") - 1;
            if (typeChoice < 0 || typeChoice >= types.size()) {
                cout << "Invalid selection!\n";
                pressEnterToContinue();
                continue;
            }
            t.typeId = types[typeChoice].id;
            t.priceEach = types[typeChoice].price;

            t.quantity = inputInt("Quantity: ");
            if (t.quantity <= 0) {
                cout << "Quantity must be at least 1.\n";
                pressEnterToContinue();
                continue;
            }

            vector<DiscountType> discounts = app.getAllDiscountTypes(true);
            string discountId = "";
            if (!discounts.empty()) {
                cout << "\n--- Select Discount ---\n";
                cout << "0. No discount\n";
                for (int i = 0; i < discounts.size(); i++) {
                    cout << i + 1 << ". " << discounts[i].name << " - "
                        << fixed << setprecision(0) << discounts[i].percent << "%\n";
                }

                int discountChoice = inputInt("Select discount (number): ");
                if (discountChoice > 0 && discountChoice <= discounts.size()) {
                    discountId = discounts[discountChoice - 1].id;
                    t.discountId = discountId;
                    t.discountPercent = discounts[discountChoice - 1].percent;
                }
            }

            t.date = inputLine("Visit date (YYYY-MM-DD, today if empty): ");
            if (t.date.empty()) t.date = getCurrentDate();

            if (!isValidDate(t.date)) {
                cout << "Invalid date format!\n";
                pressEnterToContinue();
                continue;
            }

            t.purchaseMethod = "walk-in";
            t.status = "valid";

            double total = t.total();
            cout << "\n=== ORDER SUMMARY ===\n";
            cout << "Customer: " << customers[custChoice].name << endl;
            cout << "Ticket Type: " << types[typeChoice].name << endl;
            cout << "Quantity: " << t.quantity << endl;
            cout << "Price each: RM " << fixed << setprecision(2) << t.priceEach << endl;
            cout << "Discount: " << t.discountPercent << "%\n";
            cout << "Date: " << t.date << endl;
            cout << "TOTAL: RM " << fixed << setprecision(2) << total << endl;

            string confirm = inputLine("\nConfirm creation? (yes/no): ");
            if (confirm == "yes" || confirm == "y") {
                if (app.db.addTicket(t)) {
                    cout << "Ticket created successfully!\n";
                    cout << "Ticket ID: " << t.id << "\n";
                }
                else {
                    cout << "Failed to create ticket.\n";
                }
            }
            else {
                cout << "Ticket creation cancelled.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            cout << "\n=== ALL TICKETS ==============================\n";
            vector<Ticket> tickets = app.getAllTickets();

            if (tickets.empty()) {
                cout << "No tickets found.\n";
            }
            else {
                cout << left << setw(12) << "Ticket ID"
                    << setw(15) << "Customer ID"
                    << setw(12) << "Type"
                    << setw(8) << "Qty"
                    << setw(12) << "Total"
                    << setw(12) << "Date"
                    << setw(10) << "Status" << endl;
                cout << string(85, '-') << endl;

                for (auto& t : tickets) {
                    TicketType* tt = app.getTicketTypeById(t.typeId);
                    string typeName = tt ? tt->name : t.typeId;
                    delete tt;

                    cout << left << setw(12) << t.id
                        << setw(15) << t.customerId
                        << setw(12) << typeName
                        << setw(8) << t.quantity
                        << "RM " << setw(9) << fixed << setprecision(2) << t.total()
                        << setw(12) << t.date
                        << setw(10) << t.status << endl;
                }
                cout << "\nTotal tickets: " << tickets.size() << endl;
            }
            pressEnterToContinue();
        }
        else if (choice == "3") {
            cout << "\n=== SEARCH TICKETS ===========================\n";
            cout << "Search by:\n";
            cout << "1. Customer Name\n";
            cout << "2. Date Range\n";
            cout << "3. Ticket Type\n";
            cout << "4. Back\n";
            cout << "Choose: ";

            string searchChoice;
            getline(cin, searchChoice);

            if (searchChoice == "1") {
                string name = inputLine("Enter customer name: ");
                vector<Ticket> tickets = app.searchTicketsByCustomerName(name);

                cout << "\n=== SEARCH RESULTS ===\n";
                if (tickets.empty()) {
                    cout << "No tickets found.\n";
                }
                else {
                    cout << "Found " << tickets.size() << " ticket(s):\n";
                    for (auto& t : tickets) {
                        Customer* cust = app.findCustomerById(t.customerId);
                        TicketType* ticketType = app.getTicketTypeById(t.typeId);

                        cout << "Ticket ID: " << t.id
                            << " | Customer: " << (cust ? cust->name : t.customerId)
                            << " | Type: " << (ticketType ? ticketType->name : t.typeId)
                            << " | Qty: " << t.quantity
                            << " | Total: RM " << fixed << setprecision(2) << t.total()
                            << " | Date: " << t.date
                            << " | Status: " << t.status << endl;

                        if (cust) delete cust;
                        if (ticketType) delete ticketType;
                    }
                }
                pressEnterToContinue();
            }
            else if (searchChoice == "2") {
                string start = inputLine("Start date (YYYY-MM-DD): ");
                string end = inputLine("End date (YYYY-MM-DD): ");

                if (!isValidDate(start) || !isValidDate(end)) {
                    cout << "Invalid date format!\n";
                    pressEnterToContinue();
                    continue;
                }

                vector<Ticket> tickets = app.searchTicketsByDateRange(start, end);

                cout << "\n=== TICKETS FROM " << start << " TO " << end << " ===\n";
                if (tickets.empty()) {
                    cout << "No tickets found.\n";
                }
                else {
                    double totalRevenue = 0;
                    for (auto& t : tickets) {
                        if (t.status != "cancelled") {
                            totalRevenue += t.total();
                        }
                    }

                    cout << "Total tickets: " << tickets.size() << endl;
                    cout << "Total revenue: RM " << fixed << setprecision(2) << totalRevenue << endl;
                }
                pressEnterToContinue();
            }
            else if (searchChoice == "3") {
                string typeId = inputLine("Enter Ticket Type ID: ");
                TicketType* tt = app.getTicketTypeById(typeId);

                if (!tt) {
                    cout << "Ticket type not found.\n";
                }
                else {
                    vector<Ticket> tickets = app.searchTicketsByCustomerName(tt->name);

                    cout << "\n=== TICKETS OF TYPE " << tt->name << " ===\n";
                    if (tickets.empty()) {
                        cout << "No tickets found for this type.\n";
                    }
                    else {
                        for (auto& t : tickets) {
                            cout << "Ticket ID: " << t.id
                                << " | Customer ID: " << t.customerId
                                << " | Quantity: " << t.quantity
                                << " | Total: RM " << fixed << setprecision(2) << t.total()
                                << " | Date: " << t.date
                                << " | Status: " << t.status << endl;
                        }
                    }
                }
                pressEnterToContinue();
            }
            else if (searchChoice == "4") {
                continue;
            }
        }
        else if (choice == "4") {
            string ticketId = inputLine("Enter Ticket ID to cancel: ");
            string reason = inputLine("Cancellation reason: ");

            if (app.cancelTicket(ticketId, reason)) {
                cout << "Ticket cancelled successfully.\n";
            }
            else {
                cout << "Failed to cancel ticket.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "5") {
            cout << "\n=== ALL CUSTOMERS ============================\n";
            vector<Customer> customers = app.getAllCustomers();

            if (customers.empty()) {
                cout << "No customers found.\n";
            }
            else {
                cout << left << setw(12) << "Customer ID"
                    << setw(20) << "Name"
                    << setw(15) << "Phone"
                    << setw(25) << "Email"
                    << setw(12) << "Total Spent" << endl;
                cout << string(85, '-') << endl;

                for (auto& c : customers) {
                    cout << left << setw(12) << c.id
                        << setw(20) << c.name
                        << setw(15) << c.phone
                        << setw(25) << c.email
                        << "RM " << setw(9) << fixed << setprecision(2) << c.totalSpent << endl;
                }
                cout << "\nTotal customers: " << customers.size() << endl;
            }
            pressEnterToContinue();
        }
        else if (choice == "6") {
            Customer c;
            int nextNum = app.db.getNextAutoIncrement(CUSTOMERS_TABLE, "customerId", "CUST-");
            c.id = generateID("CUST-", nextNum);

            cout << "\n=== ADD NEW CUSTOMER ===\n";
            cout << "Generated Customer ID: " << c.id << endl;

            c.name = inputLine("Name: ");
            c.phone = inputLine("Phone: ");
            c.email = inputLine("Email: ");
            c.birthdate = inputLine("Birthdate (YYYY-MM-DD): ");

            if (app.db.addCustomer(c)) {
                cout << "Customer added successfully.\n";
            }
            else {
                cout << "Failed to add customer.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "7") {
            break;
        }
        else {
            cout << "Invalid choice!\n";
            pressEnterToContinue();
        }
    }
}

// ================================================================
// ADMIN PRODUCTS MENU
// ================================================================
void adminFoodDrinkMenu(AppState& app) {
    while (true) {
        system("cls");
        cout << "\n=== ADMIN: PRODUCTS SALES ===================\n";
        cout << "1. Add New Product\n";
        cout << "2. Make New Sale\n";
        cout << "3. View All Sales\n";
        cout << "4. View All Products\n";
        cout << "5. Search Products\n";
        cout << "6. Back to Admin Menu\n";
        cout << "==================================================\n";
        cout << "Choose: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            Product p;
            int nextNum = app.db.getNextAutoIncrement(PRODUCTS_TABLE, "productId", "PROD-");
            p.id = generateID("PROD-", nextNum);

            cout << "\n=== ADD NEW PRODUCT ===\n";
            cout << "Generated Product ID: " << p.id << endl;

            p.name = inputLine("Product Name: ");
            p.stock = inputInt("Initial Stock: ");
            p.price = inputDouble("Price: ");

            cout << "Category:\n";
            cout << "1. Food\n";
            cout << "2. Drink\n";
            cout << "3. Merchandise\n";
            string catChoice = inputLine("Select category (1-3): ");

            if (catChoice == "1") p.category = "Food";
            else if (catChoice == "2") p.category = "Drink";
            else if (catChoice == "3") p.category = "Merchandise";
            else p.category = "Other";

            p.subcategory = inputLine("Subcategory: ");
            p.supplier = inputLine("Supplier: ");

            p.reorderLevel = inputInt("Reorder Level (default 5): ");
            if (p.reorderLevel <= 0) p.reorderLevel = 5;

            if (app.db.addProduct(p)) {
                cout << "Product added successfully!\n";
            }
            else {
                cout << "Failed to add product.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            Sale s;
            int nextNum = app.db.getNextAutoIncrement(SALES_TABLE, "saleId", "SALE-");
            s.id = generateID("SALE-", nextNum);

            cout << "\n=== MAKE NEW SALE ===\n";
            cout << "Generated Sale ID: " << s.id << endl;

            vector<Product> products = app.getAllProducts();
            if (products.empty()) {
                cout << "No products available. Add products first.\n";
                pressEnterToContinue();
                continue;
            }

            cout << "\n--- Select Product ---\n";
            for (int i = 0; i < products.size(); i++) {
                cout << i + 1 << ". " << products[i].name
                    << " (Stock: " << products[i].stock
                    << ", Price: RM " << fixed << setprecision(2) << products[i].price
                    << ")\n";
            }

            int prodChoice = inputInt("\nSelect product (number): ") - 1;
            if (prodChoice < 0 || prodChoice >= products.size()) {
                cout << "Invalid selection!\n";
                pressEnterToContinue();
                continue;
            }

            s.productId = products[prodChoice].id;

            if (products[prodChoice].stock <= 0) {
                cout << "Product is out of stock!\n";
                pressEnterToContinue();
                continue;
            }

            s.quantity = inputInt("Quantity: ");
            if (s.quantity <= 0) {
                cout << "Quantity must be at least 1.\n";
                pressEnterToContinue();
                continue;
            }

            if (s.quantity > products[prodChoice].stock) {
                cout << "Insufficient stock. Available: " << products[prodChoice].stock << endl;
                pressEnterToContinue();
                continue;
            }

            s.priceEach = products[prodChoice].price;
            s.discountPercent = inputDouble("Discount % (0 if none): ");
            if (s.discountPercent < 0) s.discountPercent = 0;
            if (s.discountPercent > 100) s.discountPercent = 100;

            vector<Staff> staffList = app.getAllStaff();
            if (!staffList.empty()) {
                cout << "\n--- Select Staff ---\n";
                for (int i = 0; i < staffList.size(); i++) {
                    cout << i + 1 << ". " << staffList[i].name << " (" << staffList[i].role << ")\n";
                }
                int staffChoice = inputInt("Select staff (number, 0 for none): ") - 1;
                if (staffChoice >= 0 && staffChoice < staffList.size()) {
                    s.staffId = staffList[staffChoice].id;
                }
            }

            s.date = inputLine("Sale date (YYYY-MM-DD, today if empty): ");
            if (s.date.empty()) s.date = getCurrentDate();

            cout << "Payment Method:\n";
            cout << "1. Cash\n";
            cout << "2. Card\n";
            cout << "3. Online\n";
            string payChoice = inputLine("Select (1-3): ");
            if (payChoice == "1") s.paymentMethod = "cash";
            else if (payChoice == "2") s.paymentMethod = "card";
            else if (payChoice == "3") s.paymentMethod = "online";
            else s.paymentMethod = "cash";

            double total = s.total();
            cout << "\n=== SALE SUMMARY ===\n";
            cout << "Product: " << products[prodChoice].name << endl;
            cout << "Quantity: " << s.quantity << endl;
            cout << "Price each: RM " << fixed << setprecision(2) << s.priceEach << endl;
            cout << "Discount: " << s.discountPercent << "%\n";
            cout << "Subtotal: RM " << fixed << setprecision(2) << (s.quantity * s.priceEach) << endl;
            cout << "TOTAL: RM " << fixed << setprecision(2) << total << endl;

            string confirm = inputLine("\nConfirm sale? (yes/no): ");
            if (confirm == "yes" || confirm == "y") {
                if (app.db.addSale(s)) {
                    cout << "Sale recorded successfully!\n";
                    cout << "Sale ID: " << s.id << "\n";

                    Product* updatedProd = app.findProductById(s.productId);
                    if (updatedProd) {
                        cout << "Remaining stock: " << updatedProd->stock << endl;
                        delete updatedProd;
                    }
                }
                else {
                    cout << "Failed to record sale.\n";
                }
            }
            else {
                cout << "Sale cancelled.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "3") {
            cout << "\n=== ALL SALES =================================\n";
            vector<Sale> sales = app.getAllSales();

            if (sales.empty()) {
                cout << "No sales found.\n";
            }
            else {
                cout << left << setw(12) << "Sale ID"
                    << setw(20) << "Product"
                    << setw(8) << "Qty"
                    << setw(12) << "Total"
                    << setw(12) << "Date"
                    << setw(10) << "Payment" << endl;
                cout << string(85, '-') << endl;

                double totalRevenue = 0;
                for (auto& s : sales) {
                    Product* p = app.findProductById(s.productId);
                    string productName = p ? p->name : s.productId;
                    delete p;

                    cout << left << setw(12) << s.id
                        << setw(20) << (productName.length() > 18 ? productName.substr(0, 18) + ".." : productName)
                        << setw(8) << s.quantity
                        << "RM " << setw(9) << fixed << setprecision(2) << s.total()
                        << setw(12) << s.date
                        << setw(10) << s.paymentMethod << endl;

                    totalRevenue += s.total();
                }
                cout << string(85, '-') << endl;
                cout << "Total Sales: " << sales.size() << endl;
                cout << "Total Revenue: RM " << fixed << setprecision(2) << totalRevenue << endl;
            }
            pressEnterToContinue();
        }
        else if (choice == "4") {
            cout << "\n=== ALL PRODUCTS ==============================\n";
            vector<Product> products = app.getAllProducts();

            if (products.empty()) {
                cout << "No products found.\n";
            }
            else {
                cout << left << setw(12) << "Product ID"
                    << setw(20) << "Name"
                    << setw(10) << "Stock"
                    << setw(12) << "Price"
                    << setw(15) << "Category"
                    << setw(15) << "Subcategory" << endl;
                cout << string(85, '-') << endl;

                for (auto& p : products) {
                    string stockStatus;
                    if (p.stock <= 0) stockStatus = "OUT";
                    else if (p.stock <= 5) stockStatus = "LOW";
                    else stockStatus = "OK";

                    cout << left << setw(12) << p.id
                        << setw(20) << (p.name.length() > 18 ? p.name.substr(0, 18) + ".." : p.name)
                        << setw(4) << p.stock << "(" << setw(3) << stockStatus << ")"
                        << "RM " << setw(9) << fixed << setprecision(2) << p.price
                        << setw(15) << p.category
                        << setw(15) << p.subcategory << endl;
                }

                double totalValue = 0;
                for (auto& p : products) {
                    totalValue += p.stock * p.price;
                }
                cout << "\nTotal Products: " << products.size() << endl;
                cout << "Total Inventory Value: RM " << fixed << setprecision(2) << totalValue << endl;
            }
            pressEnterToContinue();
        }
        else if (choice == "5") {
            string keyword = inputLine("Search keyword: ");
            string category = inputLine("Category filter (leave empty for all): ");

            vector<Product> results = app.searchProducts(keyword, category);

            cout << "\n=== SEARCH RESULTS ===\n";
            if (results.empty()) {
                cout << "No products found.\n";
            }
            else {
                cout << "Found " << results.size() << " product(s):\n";
                for (auto& p : results) {
                    cout << "ID: " << p.id
                        << " | Name: " << p.name
                        << " | Stock: " << p.stock
                        << " | Price: RM " << fixed << setprecision(2) << p.price
                        << " | Category: " << p.category
                        << " | Subcategory: " << p.subcategory << endl;
                }
            }
            pressEnterToContinue();
        }
        else if (choice == "6") {
            break;
        }
        else {
            cout << "Invalid choice!\n";
            pressEnterToContinue();
        }
    }
}

// ================================================================
// ADMIN INVENTORY MENU
// ================================================================
void adminInventoryMenu(AppState& app) {
    while (true) {
        system("cls");
        cout << "\n=== ADMIN: INVENTORY MANAGEMENT =================\n";
        cout << "1. View All Products\n";
        cout << "2. Update Stock\n";
        cout << "3. Low Stock Alert\n";
        cout << "4. Add Stock (Restock)\n";
        cout << "5. View Product Details\n";
        cout << "6. Back to Admin Menu\n";
        cout << "==================================================\n";
        cout << "Choose: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            vector<Product> products = app.getAllProducts();

            cout << "\n=== INVENTORY REPORT ===\n";
            if (products.empty()) {
                cout << "No products in inventory.\n";
            }
            else {
                map<string, vector<Product>> byCategory;
                map<string, double> valueByCategory;

                for (auto& p : products) {
                    byCategory[p.category].push_back(p);
                    valueByCategory[p.category] += p.stock * p.price;
                }

                cout << fixed << setprecision(2);
                for (auto& cat : byCategory) {
                    cout << "\n--- " << cat.first << " ---\n";
                    cout << string(40, '-') << endl;

                    double categoryValue = 0;
                    for (auto& p : cat.second) {
                        double itemValue = p.stock * p.price;
                        categoryValue += itemValue;

                        cout << left << setw(20) << p.name
                            << setw(8) << p.stock
                            << "RM " << setw(8) << p.price
                            << "RM " << setw(10) << itemValue
                            << " | " << (p.subcategory.length() > 15 ? p.subcategory.substr(0, 15) + ".." : p.subcategory) << endl;
                    }
                    cout << "Category Total Value: RM " << categoryValue << endl;
                }

                double totalValue = 0;
                int totalItems = 0;
                for (auto& p : products) {
                    totalValue += p.stock * p.price;
                    totalItems += p.stock;
                }

                cout << "\n=== OVERALL SUMMARY ===\n";
                cout << "Total Products: " << products.size() << endl;
                cout << "Total Items in Stock: " << totalItems << endl;
                cout << "Total Inventory Value: RM " << totalValue << endl;
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            string productId = inputLine("Product ID: ");
            Product* prod = app.findProductById(productId);

            if (!prod) {
                cout << "Product not found!\n";
                pressEnterToContinue();
                continue;
            }

            cout << "\nProduct: " << prod->name << endl;
            cout << "Current Stock: " << prod->stock << endl;
            cout << "Price: RM " << fixed << setprecision(2) << prod->price << endl;
            cout << "Current Value: RM " << fixed << setprecision(2) << (prod->stock * prod->price) << endl;

            int newStock = inputInt("New stock level: ");
            if (newStock < 0) {
                cout << "Stock cannot be negative!\n";
                delete prod;
                pressEnterToContinue();
                continue;
            }

            string reason = inputLine("Reason for update: ");

            if (app.db.updateProductStock(productId, newStock)) {
                cout << "Stock updated successfully.\n";

                if (newStock == 0) {
                    cout << "ALERT: Product is now OUT OF STOCK!\n";
                }
                else if (newStock <= 5) {
                    cout << "Warning: Low stock (" << newStock << " units)\n";
                }

                double oldValue = prod->stock * prod->price;
                double newValue = newStock * prod->price;
                cout << "Value changed from RM " << oldValue << " to RM " << newValue << endl;
            }
            else {
                cout << "Failed to update stock.\n";
            }

            delete prod;
            pressEnterToContinue();
        }
        else if (choice == "3") {
            cout << "\n=== LOW STOCK ALERT REPORT ===\n";
            vector<Product> products = app.getAllProducts();

            vector<Product> outOfStock;
            vector<Product> lowStock;

            for (auto& p : products) {
                if (p.stock <= 0) {
                    outOfStock.push_back(p);
                }
                else if (p.stock <= 5) {
                    lowStock.push_back(p);
                }
            }

            if (outOfStock.empty() && lowStock.empty()) {
                cout << "All products have sufficient stock.\n";
            }
            else {
                if (!outOfStock.empty()) {
                    cout << "\nOUT OF STOCK (" << outOfStock.size() << " items):\n";
                    for (auto& p : outOfStock) {
                        cout << "  - " << p.name << " (" << p.id << ")\n";
                    }
                }

                if (!lowStock.empty()) {
                    cout << "\nLOW STOCK (" << lowStock.size() << " items):\n";
                    for (auto& p : lowStock) {
                        cout << "  - " << p.name << " (" << p.id << ") - Only "
                            << p.stock << " units left\n";
                    }
                }
            }
            pressEnterToContinue();
        }
        else if (choice == "4") {
            string productId = inputLine("Product ID: ");
            Product* prod = app.findProductById(productId);
            if (!prod) {
                cout << "Product not found!\n";
                pressEnterToContinue();
                continue;
            }
            cout << "\nProduct: " << prod->name << endl;
            cout << "Current Stock: " << prod->stock << endl;
            int addQty = inputInt("Quantity to add: ");
            if (addQty <= 0) {
                cout << "Quantity must be at least 1!\n";
                delete prod;
                pressEnterToContinue();
                continue;
            }
            string supplier = inputLine("Supplier (leave empty to keep current): ");
            if (supplier.empty()) {
                supplier = prod->supplier;
            }
            if (app.db.addProductStock(productId, addQty, supplier)) {
                cout << "Stock increased by " << addQty << " units successfully.\n";
                cout << "New Stock: " << (prod->stock + addQty) << endl;
            }
            else {
                cout << "Failed to add stock.\n";
            }
            delete prod;
            pressEnterToContinue();
        }
        else if (choice == "5") {
            string productId = inputLine("Product ID: ");
            Product* prod = app.findProductById(productId);

            if (!prod) {
                cout << "Product not found!\n";
                pressEnterToContinue();
                continue;
            }

            cout << "\n=== PRODUCT DETAILS ===\n";
            cout << "Product ID: " << prod->id << endl;
            cout << "Name: " << prod->name << endl;
            cout << "Stock: " << prod->stock << " units" << endl;
            cout << "Price: RM " << fixed << setprecision(2) << prod->price << endl;
            cout << "Category: " << prod->category << endl;
            cout << "Subcategory: " << prod->subcategory << endl;
            cout << "Supplier: " << (prod->supplier.empty() ? "Not specified" : prod->supplier) << endl;
            cout << "Reorder Level: " << prod->reorderLevel << " units" << endl;
            cout << "Current Value: RM " << fixed << setprecision(2) << (prod->stock * prod->price) << endl;

            if (prod->stock <= 0) {
                cout << "Status: OUT OF STOCK\n";
            }
            else if (prod->stock <= prod->reorderLevel) {
                cout << "Status: LOW STOCK (Reorder needed)\n";
            }
            else if (prod->stock <= 10) {
                cout << "Status: MEDIUM STOCK\n";
            }
            else {
                cout << "Status: GOOD STOCK\n";
            }

            delete prod;
            pressEnterToContinue();
        }
        else if (choice == "6") {
            break;
        }
        else {
            cout << "Invalid choice!\n";
            pressEnterToContinue();
        }
    }
}

// ================================================================
// ADMIN STAFF MENU
// ================================================================
void adminStaffMenu(AppState& app) {
    while (true) {
        system("cls");
        cout << "\n=== ADMIN: STAFF MANAGEMENT =====================\n";
        cout << "1. Add New Staff\n";
        cout << "2. View All Staff\n";
        cout << "3. Search Staff\n";
        cout << "4. Update Staff Information\n";
        cout << "5. Create Staff User Account\n";
        cout << "6. Back to Admin Menu\n";
        cout << "==================================================\n";
        cout << "Choose: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            Staff s;
            int nextNum = app.db.getNextAutoIncrement(STAFF_TABLE, "staffId", "STF-");
            s.id = generateID("STF-", nextNum);

            cout << "\n=== ADD NEW STAFF ===\n";
            cout << "Generated Staff ID: " << s.id << endl;

            s.name = inputLine("Full Name: ");
            s.role = inputLine("Role/Position: ");
            s.department = inputLine("Department: ");
            s.phone = inputLine("Phone: ");
            s.email = inputLine("Email: ");
            s.salary = inputDouble("Salary: ");
            s.hire_Date = inputLine("Hire Date (YYYY-MM-DD): ");
            s.schedule = inputLine("Schedule (e.g., Mon-Fri 9AM-6PM): ");

            if (app.db.addStaff(s)) {
                cout << "Staff added successfully!\n";
            }
            else {
                cout << "Failed to add staff.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            cout << "\n=== ALL STAFF ================================\n";
            vector<Staff> staffList = app.getAllStaff();

            if (staffList.empty()) {
                cout << "No staff found.\n";
            }
            else {
                cout << left << setw(10) << "Staff ID"
                    << setw(20) << "Name"
                    << setw(15) << "Role"
                    << setw(15) << "Department"
                    << setw(15) << "Phone" << endl;
                cout << string(80, '-') << endl;

                for (auto& s : staffList) {
                    cout << left << setw(10) << s.id
                        << setw(20) << s.name
                        << setw(15) << s.role
                        << setw(15) << s.department
                        << setw(15) << s.phone << endl;
                }

                map<string, int> staffByDept;
                for (auto& s : staffList) {
                    staffByDept[s.department]++;
                }

                cout << "\n=== STAFF SUMMARY ===\n";
                cout << "Total Staff: " << staffList.size() << endl;
                for (auto& dept : staffByDept) {
                    cout << dept.first << ": " << dept.second << " staff\n";
                }
            }
            pressEnterToContinue();
        }
        else if (choice == "3") {
            string keyword = inputLine("Search by name or role: ");

            vector<Staff> allStaff = app.getAllStaff();
            vector<Staff> results;

            for (auto& s : allStaff) {
                if (s.name.find(keyword) != string::npos ||
                    s.role.find(keyword) != string::npos ||
                    s.department.find(keyword) != string::npos) {
                    results.push_back(s);
                }
            }

            cout << "\n=== SEARCH RESULTS ===\n";
            if (results.empty()) {
                cout << "No staff found matching '" << keyword << "'\n";
            }
            else {
                cout << "Found " << results.size() << " staff member(s):\n";
                for (auto& s : results) {
                    cout << "ID: " << s.id
                        << " | Name: " << s.name
                        << " | Role: " << s.role
                        << " | Dept: " << s.department
                        << " | Phone: " << s.phone << endl;
                }
            }
            pressEnterToContinue();
        }
        else if (choice == "4") {
            string staffId = inputLine("Enter Staff ID to update: ");
            Staff* staff = app.findStaffById(staffId);
            if (!staff) {
                cout << "Staff not found!\n";
                pressEnterToContinue();
                continue;
            }
            cout << "\n=== UPDATE STAFF INFORMATION ===\n";
            cout << "Leave field empty to keep current value.\n";
            string name = inputLine("Full Name (" + staff->name + "): ");
            if (!name.empty()) staff->name = name;
            string role = inputLine("Role/Position (" + staff->role + "): ");
            if (!role.empty()) staff->role = role;
            string department = inputLine("Department (" + staff->department + "): ");
            if (!department.empty()) staff->department = department;
            string phone = inputLine("Phone (" + staff->phone + "): ");
            if (!phone.empty()) staff->phone = phone;
            string email = inputLine("Email (" + staff->email + "): ");
            if (!email.empty()) staff->email = email;
            string salaryStr = inputLine("Salary (" + to_string(staff->salary) + "): ");
            if (!salaryStr.empty()) staff->salary = stod(salaryStr);
            if (app.db.updateStaff(*staff)) {
                cout << "Staff information updated successfully!\n";
            }
            else {
                cout << "Failed to update staff information.\n";
            }
            delete staff;
            pressEnterToContinue();
        }
        else if (choice == "5") {
            string staffId = inputLine("Enter Staff ID to create user account: ");
            Staff* staff = app.findStaffById(staffId);
            if (!staff) {
                cout << "Staff not found!\n";
                pressEnterToContinue();
                continue;
            }
            string username = inputLine("Username: ");
            string password = inputLine("Password: ");
            if (app.db.createStaffUserAccount(staffId, username, password)) {
                cout << "User account created successfully for " << staff->name << "!\n";
            }
            else {
                cout << "Failed to create user account. It may already exist.\n";
            }
            delete staff;
            pressEnterToContinue();
        }
        else if (choice == "6") {
            break;
        }
        else {
            cout << "Invalid choice!\n";
            pressEnterToContinue();
        }
    }
}

// ================================================================
// ADMIN TICKET TYPE MANAGEMENT
// ================================================================
void adminTicketTypeManagement(AppState& app) {
    while (true) {
        system("cls");
        cout << "\n=== ADMIN: TICKET TYPE MANAGEMENT ==============\n";
        cout << "1. View All Ticket Types\n";
        cout << "2. Add New Ticket Type\n";
        cout << "3. Edit Ticket Type\n";
        cout << "4. Delete Ticket Type\n";
        cout << "5. Back to Admin Menu\n";
        cout << "==================================================\n";
        cout << "Choose: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            cout << "\n=== AVAILABLE TICKET TYPES ===\n";
            vector<TicketType> types = app.getAllTicketTypes(false);

            if (types.empty()) {
                cout << "No ticket types found.\n";
            }
            else {
                cout << left << setw(12) << "Type ID"
                    << setw(15) << "Name"
                    << setw(10) << "Price"
                    << setw(20) << "Age Range"
                    << setw(8) << "Status" << endl;
                cout << string(65, '-') << endl;

                for (auto& tt : types) {
                    cout << left << setw(12) << tt.id
                        << setw(15) << tt.name
                        << "RM " << setw(7) << fixed << setprecision(2) << tt.price
                        << setw(20) << tt.ageRange
                        << setw(8) << (tt.isActive ? "Active" : "Inactive") << endl;
                }
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            TicketType tt;
            cout << "\n=== ADD NEW TICKET TYPE ===\n";

            int nextNum = app.db.getNextAutoIncrement(TICKET_TYPES_TABLE, "type_id", "TYP-");
            tt.id = generateID("TYP-", nextNum);

            cout << "Generated Type ID: " << tt.id << endl;

            while (true) {
                tt.name = inputLine("Ticket Type Name: ");
                if (!tt.name.empty()) break;
                printError("Name is required!");
            }

            tt.price = inputDouble("Price: ");
            tt.ageRange = inputLine("Age Range: ");
            tt.description = inputLine("Description: ");
            tt.isActive = true;

            if (app.db.addTicketType(tt)) {
                cout << "Ticket type added successfully!\n";
            }
            else {
                cout << "Failed to add ticket type.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "3") {
            string typeId = inputLine("Enter Ticket Type ID to edit: ");
            TicketType* tt = app.findTicketTypeById(typeId);
            if (!tt) {
                cout << "Ticket type not found!\n";
                pressEnterToContinue();
                continue;
            }
            cout << "\n=== EDIT TICKET TYPE ===\n";
            cout << "Leave field empty to keep current value.\n";
            string name = inputLine("Ticket Type Name (" + tt->name + "): ");
            if (!name.empty()) tt->name = name;
            string priceStr = inputLine("Price (" + to_string(tt->price) + "): ");
            if (!priceStr.empty()) tt->price = stod(priceStr);
            string ageRange = inputLine("Age Range (" + tt->ageRange + "): ");
            if (!ageRange.empty()) tt->ageRange = ageRange;
            string description = inputLine("Description (" + tt->description + "): ");
            if (!description.empty()) tt->description = description;
            string statusStr = inputLine("Is Active (yes/no) (" + string(tt->isActive ? "yes" : "no") + "): ");
            if (!statusStr.empty()) {
                tt->isActive = (statusStr == "yes" || statusStr == "y");
            }
            if (app.db.updateTicketType(*tt)) {
                cout << "Ticket type updated successfully!\n";
            }
            else {
                cout << "Failed to update ticket type.\n";
            }
            delete tt;
            pressEnterToContinue();
        }
        else if (choice == "4") {
            string typeId = inputLine("Enter Ticket Type ID to delete: ");

            if (app.db.deleteTicketType(typeId)) {
                cout << "Ticket type deleted successfully!\n";
            }
            else {
                cout << "Failed to delete ticket type.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "5") {
            break;
        }
        else {
            cout << "Invalid choice!\n";
            pressEnterToContinue();
        }
    }
}

// ================================================================
// ADMIN SEARCH MENU
// ================================================================
void adminSearchMenu(AppState& app) {
    while (true) {
        system("cls");
        cout << "\n=== ADMIN: SEARCH FUNCTIONS ====================\n";
        cout << "1. Search Tickets by Customer Name\n";
        cout << "2. Search Tickets by Date Range\n";
        cout << "3. Search Products\n";
        cout << "4. Back to Admin Menu\n";
        cout << "==================================================\n";
        cout << "Choose: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            string name = inputLine("Enter customer name (or part): ");
            vector<Ticket> tickets = app.searchTicketsByCustomerName(name);

            cout << "\n=== SEARCH RESULTS ===\n";
            if (tickets.empty()) {
                cout << "No tickets found.\n";
            }
            else {
                cout << left << setw(12) << "Ticket ID"
                    << setw(15) << "Customer ID"
                    << setw(12) << "Type"
                    << setw(8) << "Qty"
                    << setw(12) << "Total"
                    << setw(12) << "Date"
                    << setw(10) << "Status" << endl;
                cout << string(80, '-') << endl;

                for (auto& t : tickets) {
                    cout << left << setw(12) << t.id
                        << setw(15) << t.customerId
                        << setw(12) << t.typeId
                        << setw(8) << t.quantity
                        << "RM " << setw(9) << fixed << setprecision(2) << t.total()
                        << setw(12) << t.date
                        << setw(10) << t.status << endl;
                }
                cout << "\nTotal found: " << tickets.size() << " tickets\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            string startDate = inputLine("Start Date (YYYY-MM-DD): ");
            string endDate = inputLine("End Date (YYYY-MM-DD): ");

            if (!isValidDate(startDate) || !isValidDate(endDate)) {
                cout << "Invalid date format!\n";
                pressEnterToContinue();
                continue;
            }

            vector<Ticket> tickets = app.searchTicketsByDateRange(startDate, endDate);

            cout << "\n=== TICKETS FROM " << startDate << " TO " << endDate << " ===\n";
            if (tickets.empty()) {
                cout << "No tickets found in this date range.\n";
            }
            else {
                double totalRevenue = 0;
                for (auto& t : tickets) {
                    if (t.status != "cancelled") {
                        totalRevenue += t.total();
                    }
                }

                cout << "Total Tickets: " << tickets.size() << endl;
                cout << "Total Revenue: RM " << fixed << setprecision(2) << totalRevenue << endl;
            }
            pressEnterToContinue();
        }
        else if (choice == "3") {
            string keyword = inputLine("Search keyword: ");
            string category = inputLine("Category filter (leave empty for all): ");

            vector<Product> products = app.searchProducts(keyword, category);

            cout << "\n=== PRODUCT SEARCH RESULTS ===\n";
            if (products.empty()) {
                cout << "No products found.\n";
            }
            else {
                cout << left << setw(12) << "Product ID"
                    << setw(20) << "Name"
                    << setw(10) << "Stock"
                    << setw(12) << "Price"
                    << setw(15) << "Category"
                    << setw(15) << "Subcategory" << endl;
                cout << string(85, '-') << endl;

                for (auto& p : products) {
                    cout << left << setw(12) << p.id
                        << setw(20) << (p.name.length() > 18 ? p.name.substr(0, 18) + ".." : p.name)
                        << setw(10) << p.stock
                        << "RM " << setw(9) << fixed << setprecision(2) << p.price
                        << setw(15) << p.category
                        << setw(15) << p.subcategory << endl;
                }
            }
            pressEnterToContinue();
        }
        else if (choice == "4") {
            break;
        }
        else {
            cout << "Invalid choice!\n";
            pressEnterToContinue();
        }
    }
}

// ================================================================
// ADMIN DELETE MENU
// ================================================================
void adminDeleteMenu(AppState& app) {
    while (true) {
        system("cls");
        cout << "\n=== ADMIN: DELETE OPERATIONS ===================\n";
        cout << "WARNING: These actions cannot be undone!\n\n";
        cout << "1. Cancel Ticket\n";
        cout << "2. Delete Product\n";
        cout << "3. Delete Sale Record\n";
        cout << "4. Back to Admin Menu\n";
        cout << "==================================================\n";
        cout << "Choose: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            string ticketId = inputLine("Enter Ticket ID to cancel: ");
            string reason = inputLine("Cancellation reason: ");

            cout << "\nAre you sure you want to cancel ticket " << ticketId << "? (yes/no): ";
            string confirm;
            getline(cin, confirm);

            if (confirm == "yes" || confirm == "y") {
                if (app.cancelTicket(ticketId, reason)) {
                    cout << "Ticket cancelled successfully.\n";
                }
                else {
                    cout << "Failed to cancel ticket.\n";
                }
            }
            else {
                cout << "Cancellation aborted.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            string productId = inputLine("Enter Product ID to delete: ");

            cout << "\nAre you sure you want to DELETE product " << productId << "? (yes/no): ";
            string confirm;
            getline(cin, confirm);

            if (confirm == "yes" || confirm == "y") {
                if (app.deleteProduct(productId)) {
                    cout << "Product deleted successfully.\n";
                }
                else {
                    cout << "Failed to delete product.\n";
                }
            }
            else {
                cout << "Deletion aborted.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "3") {
            string saleId = inputLine("Enter Sale ID to delete: ");

            cout << "\nAre you sure you want to DELETE sale record " << saleId << "? (yes/no): ";
            string confirm;
            getline(cin, confirm);

            if (confirm == "yes" || confirm == "y") {
                if (app.deleteSale(saleId)) {
                    cout << "Sale record deleted successfully.\n";
                    cout << "Note: Product stock has been restored.\n";
                }
                else {
                    cout << "Failed to delete sale record.\n";
                }
            }
            else {
                cout << "Deletion aborted.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "4") {
            break;
        }
        else {
            cout << "Invalid choice!\n";
            pressEnterToContinue();
        }
    }
}

// ================================================================
// ADMIN CUSTOMER MANAGEMENT
// ================================================================
void adminCustomerManagement(AppState& app) {
    while (true) {
        system("cls");
        cout << "\n=== ADMIN: CUSTOMER MANAGEMENT ==================\n";
        cout << "1. View All Customers\n";
        cout << "2. Search Customers\n";
        cout << "3. View Customer Details\n";
        cout << "4. Back to Admin Menu\n";
        cout << "==================================================\n";
        cout << "Choose: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            vector<Customer> customers = app.getAllCustomers();

            cout << "\n=== ALL CUSTOMERS ============================\n";
            if (customers.empty()) {
                cout << "No customers found.\n";
            }
            else {
                cout << left << setw(12) << "Customer ID"
                    << setw(20) << "Name"
                    << setw(15) << "Phone"
                    << setw(25) << "Email"
                    << setw(12) << "Total Spent" << endl;
                cout << string(85, '-') << endl;

                double grandTotal = 0;
                for (auto& c : customers) {
                    cout << left << setw(12) << c.id
                        << setw(20) << c.name
                        << setw(15) << c.phone
                        << setw(25) << c.email
                        << "RM " << setw(9) << fixed << setprecision(2) << c.totalSpent << endl;

                    grandTotal += c.totalSpent;
                }
                cout << string(85, '-') << endl;
                cout << "Total Customers: " << customers.size() << endl;
                cout << "Grand Total Spent: RM " << fixed << setprecision(2) << grandTotal << endl;
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            string keyword = inputLine("Search by name, phone, or email: ");

            vector<Customer> allCustomers = app.getAllCustomers();
            vector<Customer> results;

            for (auto& c : allCustomers) {
                if (c.name.find(keyword) != string::npos ||
                    c.phone.find(keyword) != string::npos ||
                    c.email.find(keyword) != string::npos) {
                    results.push_back(c);
                }
            }

            cout << "\n=== SEARCH RESULTS ===\n";
            if (results.empty()) {
                cout << "No customers found matching '" << keyword << "'\n";
            }
            else {
                cout << "Found " << results.size() << " customer(s):\n";
                for (auto& c : results) {
                    cout << "ID: " << c.id
                        << " | Name: " << c.name
                        << " | Phone: " << c.phone
                        << " | Email: " << c.email
                        << " | Total Spent: RM " << fixed << setprecision(2) << c.totalSpent << endl;
                }
            }
            pressEnterToContinue();
        }
        else if (choice == "3") {
            string customerId = inputLine("Enter Customer ID to view details: ");
            Customer* cust = app.findCustomerById(customerId);
            if (!cust) {
                cout << "Customer not found!\n";
                pressEnterToContinue();
                continue;
            }
            cout << "\n=== CUSTOMER DETAILS ===\n";
            cout << "Customer ID: " << cust->id << endl;
            cout << "Name: " << cust->name << endl;
            cout << "Phone: " << cust->phone << endl;
            cout << "Email: " << cust->email << endl;
            cout << "Birthdate: " << cust->birthdate << endl;
            cout << "Total Spent: RM " << fixed << setprecision(2) << cust->totalSpent << endl;
            vector<Ticket> tickets = app.getTicketsByCustomerId(cust->id);
            cout << "\n--- TICKETS PURCHASED ---\n";
            if (tickets.empty()) {
                cout << "No tickets purchased.\n";
            }
            else {
                for (auto& t : tickets) {
                    TicketType* ticketType = app.getTicketTypeById(t.typeId);
                    cout << "Ticket ID: " << t.id
                        << " | Customer: " << cust->name
                        << " | Type: " << (ticketType ? ticketType->name : t.typeId)
                        << " | Qty: " << t.quantity
                        << " | Total: RM " << fixed << setprecision(2) << t.total()
                        << " | Date: " << t.date
                        << " | Status: " << t.status << endl;
                    if (ticketType) delete ticketType;
                }
            }
            delete cust;
            pressEnterToContinue();
        }
        else if (choice == "4") {
            break;
        }
        else {
            cout << "Invalid choice!\n";
            pressEnterToContinue();
        }
    }
}

// ================================================================
// REPORT MENU
// ================================================================
void reportMenu(AppState& app) {
    while (true) {
        system("cls");
        printHeader("SYSTEM REPORTS & ANALYTICS", 90);

        cout << "\n  1. Daily Revenue Report (Last 7 Days)" << endl;
        cout << "  2. Top Selling Products" << endl;
        cout << "  3. Financial Summary" << endl;
        cout << "  4. Inventory Report" << endl;
        cout << "  5. Back to Admin Menu" << endl;

        string choice = inputLine("\nSelect option [1-5]: ");

        if (choice == "1") {
            system("cls");
            printHeader("DAILY REVENUE ANALYSIS", 90);

            map<string, double> dailyRevenue = app.db.getDailyRevenue(7);

            if (dailyRevenue.empty()) {
                printInfo("No sales data available for the last 7 days.");
            }
            else {
                drawBarChart("Revenue Breakdown (Last 7 Days)", dailyRevenue, 50);

                double totalTicketRevenue = 0, totalProductRevenue = 0;
                for (auto& item : dailyRevenue) {
                    if (item.first.find("Tickets") != string::npos) {
                        totalTicketRevenue += item.second;
                    }
                    else {
                        totalProductRevenue += item.second;
                    }
                }

                cout << "\n";
                printSubHeader("REVENUE SUMMARY", 90);
                cout << "\n  Total Ticket Revenue    : RM " << fixed << setprecision(2) << totalTicketRevenue << endl;
                cout << "  Total Products Revenue  : RM " << fixed << setprecision(2) << totalProductRevenue << endl;
                cout << "  Combined Total Revenue  : RM " << fixed << setprecision(2)
                    << (totalTicketRevenue + totalProductRevenue) << endl;
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            system("cls");
            printHeader("TOP SELLING PRODUCTS ANALYSIS", 90);

            vector<pair<string, int>> topProducts = app.db.getTopSellingProducts(10);

            if (topProducts.empty()) {
                printInfo("No sales data available.");
            }
            else {
                drawProductChart("Top 10 Best-Selling Products", topProducts, 45);

                int totalQty = 0;
                for (auto& item : topProducts) {
                    totalQty += item.second;
                }

                cout << "\n  Total Units Sold (Top 10): " << totalQty << " items" << endl;
            }
            pressEnterToContinue();
        }
        else if (choice == "3") {
            system("cls");
            printHeader("FINANCIAL SUMMARY REPORT", 90);

            vector<Ticket> tickets = app.db.getAllTickets();
            vector<Sale> sales = app.db.getAllSales();
            vector<Product> products = app.db.getAllProducts();
            vector<Customer> customers = app.db.getAllCustomers();

            double ticketRevenue = 0, productRevenue = 0;
            int validTickets = 0, cancelledTickets = 0;

            for (auto& t : tickets) {
                if (t.status == "cancelled") {
                    cancelledTickets++;
                }
                else {
                    validTickets++;
                    ticketRevenue += t.total();
                }
            }

            for (auto& s : sales) {
                productRevenue += s.total();
            }

            double inventoryValue = 0;
            for (auto& p : products) {
                inventoryValue += p.stock * p.price;
            }

            printSubHeader("REVENUE BREAKDOWN", 90);
            cout << "\n  Ticket Sales Revenue    : RM " << fixed << setprecision(2) << setw(12) << ticketRevenue << endl;
            cout << "  Products Sales Revenue  : RM " << fixed << setprecision(2) << setw(12) << productRevenue << endl;
            cout << "  TOTAL REVENUE           : RM " << fixed << setprecision(2) << setw(12)
                << (ticketRevenue + productRevenue) << endl;

            printSubHeader("BUSINESS STATISTICS", 90);
            cout << "\n  Total Registered Customers     : " << customers.size() << endl;
            cout << "  Valid Tickets Sold             : " << validTickets << endl;
            cout << "  Cancelled Tickets              : " << cancelledTickets << endl;
            cout << "  Product Transactions           : " << sales.size() << endl;
            cout << "  Products in Inventory          : " << products.size() << endl;
            cout << "  Total Inventory Value          : RM " << fixed << setprecision(2) << inventoryValue << endl;

            pressEnterToContinue();
        }
        else if (choice == "4") {
            system("cls");
            printHeader("INVENTORY REPORT", 90);
            vector<Product> products = app.getAllProducts();
            if (products.empty()) {
                printInfo("No products found in inventory.");
            }
            else {
                cout << left << setw(12) << "Product ID"
                    << setw(25) << "Name"
                    << setw(10) << "Stock"
                    << setw(12) << "Price"
                    << setw(15) << "Category"
                    << setw(15) << "Subcategory" << endl;
                cout << string(90, '-') << endl;
                for (auto& p : products) {
                    cout << left << setw(12) << p.id
                        << setw(25) << (p.name.length() > 23 ? p.name.substr(0, 23) + ".." : p.name)
                        << setw(10) << p.stock
                        << "RM " << setw(9) << fixed << setprecision(2) << p.price
                        << setw(15) << p.category
                        << setw(15) << p.subcategory << endl;
                }
            }
            pressEnterToContinue();
        }
        else if (choice == "5") {
            break;
        }
        else {
            printError("Invalid choice! Please select 1-5.");
            pressEnterToContinue();
        }
    }
}

// ================================================================
// CUSTOMER MAIN MENU
// ================================================================
void customerMainMenu(AppState& app) {
    while (true) {
        system("cls");
        cout << "\n=== CUSTOMER MENU ===============================\n";
        cout << "Welcome, " << app.currentUser->username << "!\n";
        cout << "==================================================\n";
        cout << "1. View Available Tickets\n";
        cout << "2. Purchase Ticket\n";
        cout << "3. View My Tickets\n";
        cout << "4. Search Products\n";
        cout << "5. Logout\n";
        cout << "==================================================\n";
        cout << "Choose: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            cout << "\n=== AVAILABLE TICKET TYPES ===\n";
            vector<TicketType> types = app.getAllTicketTypes(true);

            if (types.empty()) {
                cout << "No ticket types available.\n";
            }
            else {
                for (auto& tt : types) {
                    cout << "Type: " << tt.name << endl;
                    cout << "  Price: RM " << fixed << setprecision(2) << tt.price << endl;
                    cout << "  Age Range: " << tt.ageRange << endl;
                    cout << "  Description: " << tt.description << endl;
                    cout << endl;
                }
            }
            pressEnterToContinue();
        }
        else if (choice == "2") {
            customerTicketMenu(app);
        }
        else if (choice == "3") {
            if (!app.currentUser->customerId.empty()) {
                vector<Ticket> tickets = app.getTicketsByCustomerId(app.currentUser->customerId);
                cout << "\n=== MY TICKETS ===\n";
                if (tickets.empty()) {
                    cout << "You have no tickets.\n";
                }
                else {
                    for (auto& t : tickets) {
                        TicketType* tt = app.getTicketTypeById(t.typeId);
                        cout << "Ticket ID: " << t.id << endl;
                        cout << "  Type: " << (tt ? tt->name : "Unknown") << endl;
                        cout << "  Quantity: " << t.quantity << endl;
                        cout << "  Date: " << t.date << endl;
                        cout << "  Status: " << t.status << endl;
                        cout << "  Total: RM " << fixed << setprecision(2) << t.total() << endl;
                        cout << endl;
                        if (tt) delete tt;
                    }
                }
            }
            else {
                cout << "Customer information not found.\n";
            }
            pressEnterToContinue();
        }
        else if (choice == "4") {
            customerProductSearch(app);
        }
        else if (choice == "5") {
            app.logout();
            break;
        }
        else {
            cout << "Invalid choice!\n";
            pressEnterToContinue();
        }
    }
}

// ================================================================
// CUSTOMER TICKET MENU
// ================================================================
void customerTicketMenu(AppState& app) {
    if (app.currentUser->customerId.empty()) {
        cout << "Customer information not found. Please contact admin.\n";
        pressEnterToContinue();
        return;
    }

    Ticket t;
    int nextNum = app.db.getNextAutoIncrement(TICKETS_TABLE, "ticketId", "TICK-");
    t.id = generateID("TICK-", nextNum);
    t.customerId = app.currentUser->customerId;

    cout << "\n=== PURCHASE TICKET ===\n";
    cout << "Generated Ticket ID: " << t.id << endl;

    vector<TicketType> types = app.getAllTicketTypes(true);
    if (types.empty()) {
        cout << "No ticket types available.\n";
        pressEnterToContinue();
        return;
    }

    cout << "\n--- Select Ticket Type ---\n";
    for (int i = 0; i < types.size(); i++) {
        cout << i + 1 << ". " << types[i].name << " - RM "
            << fixed << setprecision(2) << types[i].price
            << " (" << types[i].ageRange << ")\n";
        cout << "   " << types[i].description << "\n\n";
    }

    int typeChoice = inputInt("\nSelect ticket type (number): ") - 1;
    if (typeChoice < 0 || typeChoice >= types.size()) {
        cout << "Invalid selection!\n";
        pressEnterToContinue();
        return;
    }
    t.typeId = types[typeChoice].id;
    t.priceEach = types[typeChoice].price;

    t.quantity = inputInt("Quantity: ");
    if (t.quantity <= 0) {
        cout << "Quantity must be at least 1.\n";
        pressEnterToContinue();
        return;
    }

    vector<DiscountType> discounts = app.getAllDiscountTypes(true);
    if (!discounts.empty()) {
        cout << "\n--- Available Discounts ---\n";
        cout << "0. No discount\n";
        for (int i = 0; i < discounts.size(); i++) {
            cout << i + 1 << ". " << discounts[i].name << " - "
                << fixed << setprecision(0) << discounts[i].percent << "%\n";
            cout << "   Conditions: " << discounts[i].conditions << "\n\n";
        }

        int discountChoice = inputInt("Select discount (number): ");
        if (discountChoice > 0 && discountChoice <= discounts.size()) {
            t.discountId = discounts[discountChoice - 1].id;
            t.discountPercent = discounts[discountChoice - 1].percent;
        }
    }

    t.date = inputLine("Visit date (YYYY-MM-DD): ");
    if (t.date.empty()) t.date = getCurrentDate();

    if (!isValidDate(t.date)) {
        cout << "Invalid date format!\n";
        pressEnterToContinue();
        return;
    }

    cout << "\n=== PAYMENT OPTIONS ===\n";
    cout << "1. Online Payment\n";
    cout << "2. Walk-in Payment\n";
    string payChoice = inputLine("Select payment method (1-2): ");
    if (payChoice == "1") {
        t.purchaseMethod = "online";
        cout << "Please make payment through our online portal.\n";
    }
    else {
        t.purchaseMethod = "walk-in";
        cout << "Please pay at the ticket counter on arrival.\n";
    }

    t.status = "pending";

    double total = t.total();
    cout << "\n=== ORDER SUMMARY ===\n";
    cout << "Ticket Type: " << types[typeChoice].name << endl;
    cout << "Quantity: " << t.quantity << endl;
    cout << "Price each: RM " << fixed << setprecision(2) << t.priceEach << endl;
    cout << "Discount: " << t.discountPercent << "%\n";
    cout << "Date: " << t.date << endl;
    cout << "Payment Method: " << t.purchaseMethod << endl;
    cout << "TOTAL: RM " << fixed << setprecision(2) << total << endl;

    string confirm = inputLine("\nConfirm purchase? (yes/no): ");
    if (confirm == "yes" || confirm == "y") {
        t.status = "valid";
        if (app.db.addTicket(t)) {
            cout << "Ticket purchased successfully!\n";
            cout << "Ticket ID: " << t.id << "\n";
            cout << "Please keep this ID for reference.\n";
        }
        else {
            cout << "Failed to purchase ticket.\n";
        }
    }
    else {
        cout << "Purchase cancelled.\n";
    }
    pressEnterToContinue();
}

// ================================================================
// CUSTOMER PRODUCT SEARCH
// ================================================================
void customerProductSearch(AppState& app) {
    string keyword = inputLine("Search products: ");
    string category = inputLine("Category (Food/Drink/Merchandise, leave empty for all): ");

    vector<Product> results = app.searchProducts(keyword, category);

    cout << "\n=== PRODUCTS AVAILABLE ===\n";
    if (results.empty()) {
        cout << "No products found.\n";
    }
    else {
        for (auto& p : results) {
            cout << "Name: " << p.name << endl;
            cout << "  Price: RM " << fixed << setprecision(2) << p.price << endl;
            cout << "  Category: " << p.category << endl;
            cout << "  Stock: " << p.stock << endl;
            if (!p.subcategory.empty()) {
                cout << "  Subcategory: " << p.subcategory << endl;
            }
            cout << endl;
        }
    }
    pressEnterToContinue();
}

// ================================================================
// ADMIN MAIN MENU
// ================================================================
void adminMainMenu(AppState& app) {
    while (true) {
        system("cls");
        printHeader("ADMINISTRATOR PANEL", 90);
        cout << "\n  Welcome, " << app.currentUser->username << "!\n\n";

        cout << "  1. Ticketing & Reservation Management\n";
        cout << "  2. Products & Food/Drink Sales\n";
        cout << "  3. Inventory Management\n";
        cout << "  4. Staff Management\n";
        cout << "  5. Ticket Type Management\n";
        cout << "  6. Customer Management\n";
        cout << "  7. Search Functions\n";
        cout << "  8. Delete Operations\n";
        cout << "  9. Reports & Analytics\n";
        cout << "  10. Logout\n";

        string choice = inputLine("\nSelect option [1-10]: ");

        if (choice == "1") {
            adminTicketingMenu(app);
        }
        else if (choice == "2") {
            adminFoodDrinkMenu(app);
        }
        else if (choice == "3") {
            adminInventoryMenu(app);
        }
        else if (choice == "4") {
            adminStaffMenu(app);
        }
        else if (choice == "5") {
            adminTicketTypeManagement(app);
        }
        else if (choice == "6") {
            adminCustomerManagement(app);
        }
        else if (choice == "7") {
            adminSearchMenu(app);
        }
        else if (choice == "8") {
            adminDeleteMenu(app);
        }
        else if (choice == "9") {
            reportMenu(app);
        }
        else if (choice == "10") {
            app.logout();
            break;
        }
        else {
            printError("Invalid choice! Please select 1-10.");
            pressEnterToContinue();
        }
    }
}

// ================================================================
// MAIN APPLICATION ENTRY
// ================================================================
int main() {
    system("cls");
    system("title Aqua Wonderland Management System");

    printHeader("AQUA WONDERLAND MANAGEMENT SYSTEM", 90);
    printInfo("Initializing system...");
    cout << "\n";

    AppState app;

    if (!app.db.connect()) {
        printError("Failed to connect to MySQL database.");
        cout << "\n  Please ensure:" << endl;
        cout << "  1. XAMPP is running" << endl;
        cout << "  2. MySQL service is started" << endl;
        cout << "  3. Database 'aqua_wonderland' exists" << endl;
        pressEnterToContinue();
        return 1;
    }

    cout << "Database connection established.\n";
    pressEnterToContinue();

    while (true) {
        User* user = loginMenu(app);

        if (!user) {
            printInfo("Exiting system. Goodbye!");
            break;
        }

        if (user->role == "admin") {
            adminMainMenu(app);
        }
        else if (user->role == "customer") {
            customerMainMenu(app);
        }
    }

    app.db.close();

    printBox("\nThank you for using Aqua Wonderland Management System!", 60);
    pressEnterToContinue();

    return 0;
}