// ======================================================================
//  SHOP ORDER PROCESSING  -  LEGACY VERSION
//  Software Engineering - Lab: Refactoring
//
//  Compile (any C++17 compiler), for example:
//      g++ -std=c++17 -Wall -Wextra -o shop shop.cpp
//  Run:
//      ./shop            (Windows: shop.exe)
// ======================================================================
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
 
using namespace std;
 
// ----------------------------------------------------------------------
//  Data classes
// ----------------------------------------------------------------------
struct Item {
    string name;
    string product;      // "BOOK", "FOOD", "ELEC", "CLOTH"
    double price;    // price of ONE unit
    int quanity;
    double weight;        // weight in kg of ONE unit
};
 
class Order {
public:
    string customerName;     // customer name
    int customerType;       // customer type: 0 = regular, 1 = premium, 2 = vip
    string countryName;  // "US", "CA", "UK" or any other country code
    bool expressShipping;    // express shipping?
    string couponType;   // "", "SAVE10", "SAVE20" or "FREESHIP"
    vector<Item> items;
 
    Order(string customer, int type, string country, bool express, string coupon) {
        customerName = customer;
        customerType = type;
        countryName = country;
        expressShipping = express;
        couponType = coupon;
    }
 
    void addItem(string name, string product, double price, int quanity, double weight) {
        Item it;
        it.name = name;
        it.product = product;
        it.price = price;
        it.quanity = quanity;
        it.weight = weight;
        items.push_back(it);
    }
};
 
// ----------------------------------------------------------------------
//  Business logic
// ----------------------------------------------------------------------
class OrderProcessor {
public:
    double lineTotal(const Item& it) {
        return it.price * it.quanity;
    }
 
    double lineWeight(const Item& it) {
        return it.weight * it.quanity;
    }
 
    // Shipping cost of an order.
    double calcShip(string country, double weight, bool express,
                    string coupon, int ctype, double amount) {
        double shipCost;
        if (coupon == "FREESHIP" || ctype == 2 || (!express && amount >= 100)) {
            shipCost = 0;
        } else {
            if (country == "US") shipCost = 5.0;
            else if (country == "CA") shipCost = 8.0;
            else if (country == "UK") shipCost = 12.0;
            else shipCost = 20.0;
            if (weight > 5) shipCost = shipCost + (weight - 5) * 1.5;
            if (express) shipCost = shipCost * 1.8;
        }
        return shipCost;
    }
 
    // Processes an order: computes all amounts, prints the invoice and
    // returns the grand total.
    double processOrder(Order& newOrder) {
        double total = 0;
        double weight = 0;
        for (size_t i = 0; i < newOrder.items.size(); i++) {
            total = total + lineTotal(newOrder.items[i]);
            weight = weight + lineWeight(newOrder.items[i]);
        }
 
        // customer discount
        double discount = 0;
        if (newOrder.customerType == 0) {
            discount = 0;
        } else if (newOrder.customerType == 1) {
            discount = total * 0.05;
            if (total > 200) discount = discount + total * 0.02;
        } else if (newOrder.customerType == 2) {
            discount = total * 0.10;
            if (total > 200) discount = discount + total * 0.05;
        }
 
        // coupon discount
        double customer = 0;
        if (newOrder.couponType == "SAVE10" && total >= 50) {
            customer = 10;
        } else if (newOrder.couponType == "SAVE20" && total >= 150) {
            customer = 20;
        }
 
        // taxes (the discounts are shared among the lines proportionally)
        double tax = 0;
        for (size_t i = 0; i < newOrder.items.size(); i++) {
            double taxRate;
            if (newOrder.countryName == "US") taxRate = 0.07;
            else if (newOrder.countryName == "CA") taxRate = 0.12;
            else if (newOrder.countryName == "UK") taxRate = 0.20;
            else taxRate = 0.0;
            if (newOrder.items[i].product == "FOOD") taxRate = 0;
            else if (newOrder.items[i].product == "BOOK") taxRate = taxRate / 2;
            double line = lineTotal(newOrder.items[i]);
            double share = 0;
            if (taxRate > 0) share = (discount + customer) * line / total;
            tax = tax + (line - share) * taxRate;
        }
 
        double sub2 = total - discount - customer;
        double ship = calcShip(newOrder.countryName, weight, newOrder.expressShipping, newOrder.couponType, newOrder.customerType, sub2);
        double grand = sub2 + tax + ship;
 
        // ---- print the invoice ----
        cout << fixed << setprecision(2);
        cout << "========================================" << endl;
        cout << "INVOICE for " << newOrder.customerName;
        if (newOrder.customerType   == 0) cout << " (REGULAR)" << endl;
        else if (newOrder.customerType == 1) cout << " (PREMIUM)" << endl;
        else if (newOrder.customerType == 2) cout << " (VIP)" << endl;
        cout << "Ship to: " << newOrder.countryName << (newOrder.expressShipping ? " [EXPRESS]" : "") << endl;
        cout << "----------------------------------------" << endl;
        for (size_t i = 0; i < newOrder.items.size(); i++) {
            cout << left << setw(14) << newOrder.items[i].name
                 << right << setw(3) << newOrder.items[i].quanity << " x "
                 << setw(8) << newOrder.items[i].price << " = "
                 << setw(9) << lineTotal(newOrder.items[i]) << endl;
        }
        cout << "----------------------------------------" << endl;
        cout << left << setw(30) << "Subtotal:" << right << setw(10) << total << endl;
        if (discount > 0) {
            cout << left << setw(30) << "Customer discount:"
                 << right << setw(10) << -discount << endl;
        }
        if (customer > 0) {
            cout << left << setw(30) << "Coupon (" + newOrder.couponType + "):"
                 << right << setw(10) << -customer << endl;
        }
        cout << left << setw(30) << "Tax:" << right << setw(10) << tax << endl;
        cout << left << setw(30) << "Shipping:" << right << setw(10) << ship << endl;
        cout << left << setw(30) << "TOTAL:" << right << setw(10) << grand << endl;
        cout << "========================================" << endl;
 
        return grand;
    }
};
 
// ======================================================================
//  TEST DRIVER  -  *** DO NOT MODIFY FROM HERE DOWN ***
//  (The scenarios are your safety net. They must keep producing exactly
//   the same invoices and totals after every refactoring.)
// ======================================================================
static vector<Order> buildScenarios() {
    vector<Order> v;
 
    Order a("Alice", 0, "US", false, "");
    a.addItem("C++ Textbook", "BOOK", 59.90, 1, 0.9);
    a.addItem("USB Cable", "ELEC", 9.99, 2, 0.1);
    v.push_back(a);
 
    Order b("Bob", 1, "CA", false, "SAVE10");
    b.addItem("Laptop", "ELEC", 899.99, 1, 2.4);
    b.addItem("Mouse", "ELEC", 25.50, 2, 0.2);
    b.addItem("Coffee Beans", "FOOD", 12.75, 3, 0.5);
    v.push_back(b);
 
    Order c("Carol", 2, "UK", true, "SAVE20");
    c.addItem("Winter Jacket", "CLOTH", 120.00, 2, 1.2);
    c.addItem("Novel", "BOOK", 15.00, 4, 0.4);
    c.addItem("Chocolate", "FOOD", 4.50, 10, 0.1);
    v.push_back(c);
 
    Order d("Dave", 0, "MX", true, "");
    d.addItem("Monitor", "ELEC", 249.00, 3, 6.5);
    d.addItem("T-Shirt", "CLOTH", 18.00, 2, 0.3);
    v.push_back(d);
 
    Order e("Eve", 1, "US", false, "FREESHIP");
    e.addItem("Notebook", "BOOK", 4.25, 2, 0.3);
    e.addItem("Candy", "FOOD", 1.50, 4, 0.05);
    v.push_back(e);
 
    Order f("Frank", 0, "DE", false, "");   // empty cart (edge case)
    v.push_back(f);
 
    return v;
}
 
int main() {
    const double expected[] = { 88.3751, 1014.9701, 316.0196, 859.7700, 14.0576, 20.0000 };
    vector<Order> scenarios = buildScenarios();
    OrderProcessor processor;
    int passed = 0;
 
    for (size_t i = 0; i < scenarios.size(); i++) {
        double total = processor.processOrder(scenarios[i]);
        bool ok = (total - expected[i] < 0.005) && (expected[i] - total < 0.005);
        cout << "[CHECK] Scenario " << (i + 1) << ": " << (ok ? "PASS" : "FAIL")
             << " (total = " << total << ", expected = " << expected[i] << ")"
             << endl << endl;
        if (ok) passed++;
    }
    cout << "RESULT: " << passed << " / " << scenarios.size()
         << " scenarios passed" << endl;
    return (passed == (int)scenarios.size()) ? 0 : 1;
}