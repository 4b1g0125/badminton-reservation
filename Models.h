#ifndef MODELS_H
#define MODELS_H

#include <string>
#include <vector>
#include <memory>

// ==========================================
// User Hierarchy (Inheritance 1)
// ==========================================

class User {
protected:
    std::string username;
    std::string password;
    std::string role; // "customer" or "admin"

public:
    User(const std::string& uname, const std::string& pwd, const std::string& r)
        : username(uname), password(pwd), role(r) {}
        
    virtual ~User() = default;

    std::string getUsername() const { return username; }
    std::string getPassword() const { return password; }
    std::string getRole() const { return role; }
    
    bool verifyPassword(const std::string& pwd) const {
        return password == pwd;
    }
};

class Customer : public User {
public:
    Customer(const std::string& uname, const std::string& pwd)
        : User(uname, pwd, "customer") {}
};

class Admin : public User {
public:
    Admin(const std::string& uname, const std::string& pwd)
        : User(uname, pwd, "admin") {}
};

// ==========================================
// Court Hierarchy (Inheritance 2 - Polymorphism)
// ==========================================

class Court {
protected:
    int courtId;
    std::string courtName;
    double basePrice;
    bool underMaintenance;

public:
    Court(int id, const std::string& name, double basePrice, bool maint = false)
        : courtId(id), courtName(name), basePrice(basePrice), underMaintenance(maint) {}

    virtual ~Court() = default;

    // Getter methods
    int getId() const { return courtId; }
    std::string getName() const { return courtName; }
    double getBasePrice() const { return basePrice; }
    bool isUnderMaintenance() const { return underMaintenance; }

    // Setter methods
    void setUnderMaintenance(bool maint) { underMaintenance = maint; }
    void setBasePrice(double price) { basePrice = price; }

    // Pure Virtual Functions - to be implemented by derived classes
    virtual double getPrice(int hour, bool isWeekend) const = 0;
    virtual std::string getType() const = 0;
};

// Standard Court: Default pricing model
class StandardCourt : public Court {
public:
    StandardCourt(int id, const std::string& name, double basePrice, bool maint = false)
        : Court(id, name, basePrice, maint) {}

    // Dynamic price logic based on hour and weekend
    double getPrice(int hour, bool isWeekend) const override {
        double multiplier = 1.0;
        
        // Peak hours (17:00 - 22:00) on weekdays: 1.3x price
        if (!isWeekend && hour >= 17 && hour < 22) {
            multiplier = 1.3;
        }
        // Weekend pricing: 1.5x price all day
        else if (isWeekend) {
            multiplier = 1.5;
        }
        
        return basePrice * multiplier;
    }

    std::string getType() const override {
        return "Standard (標準場地)";
    }
};

// Premium Court: Hardwood floor, air conditioning, premium gear
class PremiumCourt : public Court {
private:
    double amenityFee; // Extra flat amenity fee for premium court features

public:
    PremiumCourt(int id, const std::string& name, double basePrice, double amenityFee = 100.0, bool maint = false)
        : Court(id, name, basePrice, maint), amenityFee(amenityFee) {}

    // Getter for amenity fee
    double getAmenityFee() const { return amenityFee; }

    // Dynamic pricing with higher weekend multipliers and flat amenities charge
    double getPrice(int hour, bool isWeekend) const override {
        double multiplier = 1.0;

        // Weekday Peak hours (17:00 - 22:00): 1.5x price
        if (!isWeekend && hour >= 17 && hour < 22) {
            multiplier = 1.5;
        }
        // Weekend pricing: 1.8x price all day
        else if (isWeekend) {
            multiplier = 1.8;
        }

        return (basePrice * multiplier) + amenityFee;
    }

    std::string getType() const override {
        return "Premium (VIP頂級冷氣場)";
    }
};

// ==========================================
// Reservation Data Structure
// ==========================================

struct Reservation {
    std::string id;
    std::string date;     // YYYY-MM-DD
    int hour;            // 8 to 21
    int courtId;
    std::string courtName;
    std::string username;
    double price;
    std::string status;  // "Active", "Cancelled"
    std::string phone;
    std::string createdAt;
};

// ==========================================
// Purchase Data Structure
// ==========================================

struct Purchase {
    std::string id;         // PUR-XXXXX-Quantity
    std::string username;
    std::string itemName;   // e.g. "標準練習尼龍球 (Standard Nylon)"
    int quantity;
    double unitPrice;
    double totalPrice;
    std::string date;       // YYYY-MM-DD
    std::string createdAt;  // YYYY-MM-DD HH:MM:SS
};

#endif // MODELS_H
