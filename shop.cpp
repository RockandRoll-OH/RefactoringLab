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
    string cat;      // "BOOK", "FOOD", "ELEC", "CLOTH"
    double price;    // price of ONE unit
    int qty;
    double w;        // weight in kg of ONE unit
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
 
    void addItem(string n, string cat, double p, int q, double w) {
        Item it;
        it.name = n;
        it.cat = cat;
        it.price = p;
        it.qty = q;
        it.w = w;
        items.push_back(it);
    }
};
 
// ----------------------------------------------------------------------
//  Business logic
// ----------------------------------------------------------------------
class OrderProcessor {
public:
    double lineTotal(const Item& it) {
        return it.price * it.qty;
    }
 
    double lineWeight(const Item& it) {
        return it.w * it.qty;
    }
 
    // Shipping cost of an order.
    double calcShip(string country, double weight, bool express,
                    string coupon, int ctype, double amount) {
        double s;
        if (coupon == "FREESHIP" || ctype == 2 || (!express && amount >= 100)) {
            s = 0;
        } else {
            if (country == "US") s = 5.0;
            else if (country == "CA") s = 8.0;
            else if (country == "UK") s = 12.0;
            else s = 20.0;
            if (weight > 5) s = s + (weight - 5) * 1.5;
            if (express) s = s * 1.8;
        }
        return s;
    }
 
    // Processes an order: computes all amounts, prints the invoice and
    // returns the grand total.
    double processOrder(Order& o) {
        double t = 0;
        double w = 0;
        for (size_t i = 0; i < o.items.size(); i++) {
            t = t + lineTotal(o.items[i]);
            w = w + lineWeight(o.items[i]);
        }
 
        // customer discount
        double d = 0;
        if (o.customerType == 0) {
            d = 0;
        } else if (o.customerType == 1) {
            d = t * 0.05;
            if (t > 200) d = d + t * 0.02;
        } else if (o.customerType == 2) {
            d = t * 0.10;
            if (t > 200) d = d + t * 0.05;
        }
 
        // coupon discount
        double customer = 0;
        if (o.couponType == "SAVE10" && t >= 50) {
            customer = 10;
        } else if (o.couponType == "SAVE20" && t >= 150) {
            customer = 20;
        }
 
        // taxes (the discounts are shared among the lines proportionally)
        double tax = 0;
        for (size_t i = 0; i < o.items.size(); i++) {
            double r;
            if (o.countryName == "US") r = 0.07;
            else if (o.countryName == "CA") r = 0.12;
            else if (o.countryName == "UK") r = 0.20;
            else r = 0.0;
            if (o.items[i].cat == "FOOD") r = 0;
            else if (o.items[i].cat == "BOOK") r = r / 2;
            double line = lineTotal(o.items[i]);
            double share = 0;
            if (t > 0) share = (d + customer) * line / t;
            tax = tax + (line - share) * r;
        }
 
        double sub2 = t - d - customer;
        double ship = calcShip(o.countryName, w, o.expressShipping, o.couponType, o.customerType, sub2);
        double grand = sub2 + tax + ship;
 
        // ---- print the invoice ----
        cout << fixed << setprecision(2);
        cout << "========================================" << endl;
        cout << "INVOICE for " << o.customerName;
        if (o.customerType   == 0) cout << " (REGULAR)" << endl;
        else if (o.customerType == 1) cout << " (PREMIUM)" << endl;
        else if (o.customerType == 2) cout << " (VIP)" << endl;
        cout << "Ship to: " << o.countryName << (o.expressShipping ? " [EXPRESS]" : "") << endl;
        cout << "----------------------------------------" << endl;
        for (size_t i = 0; i < o.items.size(); i++) {
            cout << left << setw(14) << o.items[i].name
                 << right << setw(3) << o.items[i].qty << " x "
                 << setw(8) << o.items[i].price << " = "
                 << setw(9) << lineTotal(o.items[i]) << endl;
        }
        cout << "----------------------------------------" << endl;
        cout << left << setw(30) << "Subtotal:" << right << setw(10) << t << endl;
        if (d > 0) {
            cout << left << setw(30) << "Customer discount:"
                 << right << setw(10) << -d << endl;
        }
        if (customer > 0) {
            cout << left << setw(30) << "Coupon (" + o.couponType + "):"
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