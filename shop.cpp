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
#include <memory>
#include <string>
#include <vector>
 
using namespace std;

namespace Rules {
    constexpr double PREMIUM_DISCOUNT_RATE = 0.05;
    constexpr double GOLD_DISCOUNT_RATE = 0.07;
    constexpr double PREMIUM_BONUS_DISCOUNT_RATE = 0.02;
    constexpr double VIP_DISCOUNT_RATE = 0.10;
    constexpr double VIP_BONUS_DISCOUNT_RATE = 0.05;
    constexpr double BONUS_DISCOUNT_THRESHOLD = 200.0;
    constexpr double GOLD_BONUS_DISCOUNT_RATE = 0.03;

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
class Item {
private:
    string name_;
    string category_;
    double unitPrice_;
    int quantity_;
    double unitWeight_;

public:
    Item(const string& name, const string& category, double unitPrice, int quantity, double unitWeight)
        : name_(name), category_(category), unitPrice_(unitPrice), quantity_(quantity), unitWeight_(unitWeight) {}

    const string& name() const { return name_; }
    double unitPrice() const { return unitPrice_; }
    int quantity() const { return quantity_; }

    double total() const {
        return unitPrice_ * quantity_;
    }

    double totalWeight() const {
        return unitWeight_ * quantity_;
    }

    double taxFactor() const {
        if (category_ == "FOOD") return 0.0;
        if (category_ == "BOOK") return 0.5;
        return 1.0;
    }
};
 
class CustomerType {
public:
    virtual ~CustomerType() = default;
    virtual string label() const = 0;
    virtual double discount(double subtotal) const = 0;
    virtual bool hasFreeShipping() const { return false; }

    static shared_ptr<const CustomerType> fromCode(int code);
};

class RegularCustomer : public CustomerType {
public:
    string label() const override { return "REGULAR"; }
    double discount(double) const override { return 0.0; }
};

class Gold : public CustomerType {
public:
    string label() const override { return "GOLD"; }

    double discount(double subtotal) const override {
        double amount = subtotal * Rules::GOLD_DISCOUNT_RATE;
        if (subtotal > Rules::BONUS_DISCOUNT_THRESHOLD) {
            amount = amount + subtotal * Rules::GOLD_BONUS_DISCOUNT_RATE;
        }
        return amount;
    }
};
class PremiumCustomer : public CustomerType {
public:
    string label() const override { return "PREMIUM"; }

    double discount(double subtotal) const override {
        double amount = subtotal * Rules::PREMIUM_DISCOUNT_RATE;
        if (subtotal > Rules::BONUS_DISCOUNT_THRESHOLD) {
            amount = amount + subtotal * Rules::PREMIUM_BONUS_DISCOUNT_RATE;
        }
        return amount;
    }
};

class VipCustomer : public CustomerType {
public:
    string label() const override { return "VIP"; }
    bool hasFreeShipping() const override { return true; }

    double discount(double subtotal) const override {
        double amount = subtotal * Rules::VIP_DISCOUNT_RATE;
        if (subtotal > Rules::BONUS_DISCOUNT_THRESHOLD) {
            amount = amount + subtotal * Rules::VIP_BONUS_DISCOUNT_RATE;
        }
        return amount;
    }
};

class UnknownCustomer : public CustomerType {
public:
    string label() const override { return ""; }
    double discount(double) const override { return 0.0; }
};

shared_ptr<const CustomerType> CustomerType::fromCode(int code) {
    switch (code) {
        case 0: return make_shared<RegularCustomer>();
        case 1: return make_shared<PremiumCustomer>();
        case 2: return make_shared<VipCustomer>();
        case 3: return make_shared<Gold>();
        default: return make_shared<UnknownCustomer>();
    }
}

class Order {
private:
    string customerName_;
    shared_ptr<const CustomerType> customerType_;
    string countryName_;
    bool expressShipping_;
    string couponType_;
    vector<Item> items_;

public:
    Order(string customer, int type, string country, bool express, string coupon)
        : customerName_(customer), customerType_(CustomerType::fromCode(type)),
          countryName_(country), expressShipping_(express), couponType_(coupon) {}

    const string& customerName() const { return customerName_; }
    const CustomerType& customerType() const { return *customerType_; }
    const string& countryName() const { return countryName_; }
    bool expressShipping() const { return expressShipping_; }
    const string& couponType() const { return couponType_; }
    const vector<Item>& items() const { return items_; }

    void addItem(string name, string category, double unitPrice, int quantity, double unitWeight) {
        items_.emplace_back(name, category, unitPrice, quantity, unitWeight);
    }

    double subtotal() const {
        double total = 0;
        for (const Item& item : items_) {
            total = total + item.total();
        }
        return total;
    }

    double totalWeight() const {
        double weight = 0;
        for (const Item& item : items_) {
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
    bool freeShippingForCustomer;
    double amount;
};

struct InvoiceSummary {
    double subtotal;
    double customerDiscount;
    double couponDiscount;
    double tax;
    double shipping;
    double total;
};

class InvoicePrinter {
public:
    void print(const Order& newOrder, const InvoiceSummary& summary) const {
        cout << fixed << setprecision(2);
        cout << "========================================" << endl;
        cout << "INVOICE for " << newOrder.customerName();
        string customerLabel = newOrder.customerType().label();
        if (!customerLabel.empty()) {
            cout << " (" << customerLabel << ")" << endl;
        }

        cout << "Ship to: " << newOrder.countryName()
             << (newOrder.expressShipping() ? " [EXPRESS]" : "") << endl;
        cout << "----------------------------------------" << endl;

        for (const Item& item : newOrder.items()) {
            cout << left << setw(14) << item.name()
                 << right << setw(3) << item.quantity() << " x "
                 << setw(8) << item.unitPrice() << " = "
                 << setw(9) << item.total() << endl;
        }

        cout << "----------------------------------------" << endl;
        printAmountLine("Subtotal:", summary.subtotal);
        if (summary.customerDiscount > 0) {
            printAmountLine("Customer discount:", -summary.customerDiscount);
        }
        if (summary.couponDiscount > 0) {
            printAmountLine("Coupon (" + newOrder.couponType() + "):", -summary.couponDiscount);
        }
        printAmountLine("Tax:", summary.tax);
        printAmountLine("Shipping:", summary.shipping);
        printAmountLine("TOTAL:", summary.total);
        cout << "========================================" << endl;
    }

private:
    void printAmountLine(const string& label, double amount) const {
        cout << left << setw(30) << label << right << setw(10) << amount << endl;
    }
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
    double processOrder(const Order& newOrder) {
        InvoiceSummary summary{};
        summary.subtotal = newOrder.subtotal();
        summary.customerDiscount = newOrder.customerType().discount(summary.subtotal);
        summary.couponDiscount = calcCouponDiscount(newOrder);
        summary.tax = calcTax(newOrder, summary.subtotal, summary.customerDiscount, summary.couponDiscount);
        double discountedSubtotal = summary.subtotal - summary.customerDiscount - summary.couponDiscount;
        ShippingRequest request{
            newOrder.countryName(), newOrder.totalWeight(), newOrder.expressShipping(),
            newOrder.couponType(), newOrder.customerType().hasFreeShipping(), discountedSubtotal
        };
        summary.shipping = calcShip(request);
        summary.total = discountedSubtotal + summary.tax + summary.shipping;
        InvoicePrinter().print(newOrder, summary);
        return summary.total;
    }

    double calcCouponDiscount(const Order& newOrder) {
        double subtotal = newOrder.subtotal();
        double customer = 0;
        if (newOrder.couponType() == "SAVE10" && subtotal >= Rules::SAVE10_MIN_SUBTOTAL) {
            customer = Rules::SAVE10_DISCOUNT;
        } else if (newOrder.couponType() == "SAVE20" && subtotal >= Rules::SAVE20_MIN_SUBTOTAL) {
            customer = Rules::SAVE20_DISCOUNT;
        }
        return customer;
    }

    double calcTax(const Order& newOrder, double total, double discount, double customer) {
        // Share the discounts proportionally across the order lines.
        double tax = 0;
        for (const Item& item : newOrder.items()) {
            double taxRate = taxRateFor(newOrder.countryName()) * item.taxFactor();

            double line = item.total();
            double share = 0;
            if (taxRate > 0) share = (discount + customer) * line / total;
            tax = tax + (line - share) * taxRate;
        }
        return tax;
    }

private:
    bool qualifiesForFreeShipping(const ShippingRequest& request) {
        return request.coupon == "FREESHIP" || request.freeShippingForCustomer ||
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
 
void runGoldScenario(){
    
    Order grace("Grace", 3, "US", false, "");
    grace.addItem("Headphones", "ELEC", 150.00, 2, 0.4);
    OrderProcessor().processOrder(grace);
}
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
    runGoldScenario();
    return (passed == (int)scenarios.size()) ? 0 : 1;
}