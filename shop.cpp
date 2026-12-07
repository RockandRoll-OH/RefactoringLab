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

namespace Rules {
    constexpr double PREMIUM_DISCOUNT_RATE = 0.05;
    constexpr double PREMIUM_BONUS_DISCOUNT_RATE = 0.02;
    constexpr double VIP_DISCOUNT_RATE = 0.10;
    constexpr double VIP_BONUS_DISCOUNT_RATE = 0.05;
    constexpr double BONUS_DISCOUNT_THRESHOLD = 200.0;

    constexpr double SAVE10_MIN_SUBTOTAL = 50.0;
    constexpr double SAVE10_DISCOUNT = 10.0;
    constexpr double SAVE20_MIN_SUBTOTAL = 150.0;
    constexpr double SAVE20_DISCOUNT = 20.0;

    constexpr double US_TAX_RATE = 0.07;
    constexpr double CA_TAX_RATE = 0.12;
    constexpr double UK_TAX_RATE = 0.20;
    constexpr double DEFAULT_TAX_RATE = 0.0;

    constexpr double US_SHIPPING_BASE = 5.0;
    constexpr double CA_SHIPPING_BASE = 8.0;
    constexpr double UK_SHIPPING_BASE = 12.0;
    constexpr double OTHER_SHIPPING_BASE = 20.0;
    constexpr double FREE_SHIPPING_WEIGHT_LIMIT = 5.0;
    constexpr double OVERWEIGHT_SURCHARGE_PER_KG = 1.5;
    constexpr double EXPRESS_SHIPPING_MULTIPLIER = 1.8;
    constexpr double FREE_SHIPPING_AMOUNT_THRESHOLD = 100.0;
}
 
// ----------------------------------------------------------------------
//  Data classes
// ----------------------------------------------------------------------
struct Item {
    string name;
    string product;      // "BOOK", "FOOD", "ELEC", "CLOTH"
    double price;    // price of ONE unit
    int quantity;
    double weight;        // weight in kg of ONE unit

    double total() const {
        return price * quantity;
    }

    double totalWeight() const {
        return weight * quantity;
    }

    double taxFactor() const {
        if (product == "FOOD") return 0.0;
        if (product == "BOOK") return 0.5;
        return 1.0;
    }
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
 
    void addItem(string name, string product, double price, int quantity, double weight) {
        Item it;
        it.name = name;
        it.product = product;
        it.price = price;
        it.quantity = quantity;
        it.weight = weight;
        items.push_back(it);
    }

    double subtotal() const {
        double total = 0;
        for (const Item& item : items) {
            total = total + item.total();
        }
        return total;
    }

    double totalWeight() const {
        double weight = 0;
        for (const Item& item : items) {
            weight = weight + item.totalWeight();
        }
        return weight;
    }
};
 
// ----------------------------------------------------------------------
//  Business logic
// ----------------------------------------------------------------------
struct ShippingRequest {
    string country;
    double weight;
    bool express;
    string coupon;
    int customerType;
    double amount;
};

class OrderProcessor {
public:
    // Shipping cost of an order.
    double calcShip(const ShippingRequest& request) {
        double shipCost;
        double weightLimit = Rules::FREE_SHIPPING_WEIGHT_LIMIT;
        double weightSurcharge = Rules::OVERWEIGHT_SURCHARGE_PER_KG;
        double expressSurcharge = Rules::EXPRESS_SHIPPING_MULTIPLIER;
        if (qualifiesForFreeShipping(request)) {
            shipCost = 0;
        } else {
            shipCost = baseShippingFor(request.country);

            if (request.weight > weightLimit) {
                shipCost = shipCost + (request.weight - weightLimit) * weightSurcharge;
            }
            if (request.express) shipCost = shipCost * expressSurcharge;
        }
        return shipCost;
    }
 
    // Processes an order: computes all amounts, prints the invoice and
    // returns the grand total.
    double processOrder(Order& newOrder) {
        double discount = calcCustomerDiscount(newOrder.customerType, newOrder.subtotal());
        double customer = calcCouponDiscount(newOrder);
        double tax = calcTax(newOrder, newOrder.subtotal(), discount, customer);
        double sub2 = newOrder.subtotal() - discount - customer;
        ShippingRequest request{newOrder.countryName, newOrder.totalWeight(), newOrder.expressShipping,
                                newOrder.couponType, newOrder.customerType, sub2};
        double ship = calcShip(request);
        double grand = sub2 + tax + ship;
        printInvoice(newOrder, newOrder.subtotal(), discount, customer, tax, ship, grand);
        return grand;
    }

    double calcCustomerDiscount(int customerType, double total) {
        double discount = 0;
        double discountRate1 = Rules::PREMIUM_DISCOUNT_RATE;
        double discountRate2 = Rules::VIP_DISCOUNT_RATE;

        if (customerType == 0) {
            discount = 0;
        } else if (customerType == 1) {
            discount = total * discountRate1;
            if (total > Rules::BONUS_DISCOUNT_THRESHOLD) {
                discount = discount + total * Rules::PREMIUM_BONUS_DISCOUNT_RATE;
            }
        } else if (customerType == 2) {
            discount = total * discountRate2;
            if (total > Rules::BONUS_DISCOUNT_THRESHOLD) {
                discount = discount + total * Rules::VIP_BONUS_DISCOUNT_RATE;
            }
        }
        return discount;
    }

    double calcCouponDiscount(const Order& newOrder) {
        double subtotal = newOrder.subtotal();
        double customer = 0;
        if (newOrder.couponType == "SAVE10" && subtotal >= Rules::SAVE10_MIN_SUBTOTAL) {
            customer = Rules::SAVE10_DISCOUNT;
        } else if (newOrder.couponType == "SAVE20" && subtotal >= Rules::SAVE20_MIN_SUBTOTAL) {
            customer = Rules::SAVE20_DISCOUNT;
        }
        return customer;
    }

    double calcTax(const Order& newOrder, double total, double discount, double customer) {
        // Share the discounts proportionally across the order lines.
        double tax = 0;
        for (size_t i = 0; i < newOrder.items.size(); i++) {
            double taxRate = taxRateFor(newOrder.countryName) * newOrder.items[i].taxFactor();

            double line = newOrder.items[i].total();
            double share = 0;
            if (taxRate > 0) share = (discount + customer) * line / total;
            tax = tax + (line - share) * taxRate;
        }
        return tax;
    }

    void printInvoice(const Order& newOrder, double total, double discount,
                      double customer, double tax, double ship, double grand) {
        cout << fixed << setprecision(2);
        cout << "========================================" << endl;
        cout << "INVOICE for " << newOrder.customerName;
        if (newOrder.customerType == 0) cout << " (REGULAR)" << endl;
        else if (newOrder.customerType == 1) cout << " (PREMIUM)" << endl;
        else if (newOrder.customerType == 2) cout << " (VIP)" << endl;

        cout << "Ship to: " << newOrder.countryName
             << (newOrder.expressShipping ? " [EXPRESS]" : "") << endl;
        cout << "----------------------------------------" << endl;

        for (size_t i = 0; i < newOrder.items.size(); i++) {
            cout << left << setw(14) << newOrder.items[i].name
                 << right << setw(3) << newOrder.items[i].quantity << " x "
                 << setw(8) << newOrder.items[i].price << " = "
                 << setw(9) << newOrder.items[i].total() << endl;
        }

        cout << "----------------------------------------" << endl;
        printAmountLine("Subtotal:", total);
        if (discount > 0) {
            printAmountLine("Customer discount:", -discount);
        }
        if (customer > 0) {
            printAmountLine("Coupon (" + newOrder.couponType + "):", -customer);
        }
        printAmountLine("Tax:", tax);
        printAmountLine("Shipping:", ship);
        printAmountLine("TOTAL:", grand);
        cout << "========================================" << endl;
    }

    void printAmountLine(const string& label, double amount) {
        cout << left << setw(30) << label << right << setw(10) << amount << endl;
    }

private:
    bool qualifiesForFreeShipping(const ShippingRequest& request) {
        return request.coupon == "FREESHIP" || request.customerType == 2 ||
               (!request.express && request.amount >= Rules::FREE_SHIPPING_AMOUNT_THRESHOLD);
    }

    double baseShippingFor(const string& country) {
        if (country == "US") return Rules::US_SHIPPING_BASE;
        if (country == "CA") return Rules::CA_SHIPPING_BASE;
        if (country == "UK") return Rules::UK_SHIPPING_BASE;
        return Rules::OTHER_SHIPPING_BASE;
    }

    double taxRateFor(const string& country) {
        if (country == "US") return Rules::US_TAX_RATE;
        if (country == "CA") return Rules::CA_TAX_RATE;
        if (country == "UK") return Rules::UK_TAX_RATE;
        return Rules::DEFAULT_TAX_RATE;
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