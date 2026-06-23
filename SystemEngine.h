#ifndef SYSTEM_ENGINE_H
#define SYSTEM_ENGINE_H

#include "Models.h"
#include <vector>
#include <string>
#include <memory>

class SystemEngine {
private:
    std::vector<std::shared_ptr<Court>> courts;
    std::vector<std::shared_ptr<User>> users;
    std::vector<Reservation> bookings;
    std::vector<Purchase> purchases;
    
    // Seeding & Date Helpers
    std::string getRelativeDateStr(int offsetDays) const;
    void loadSeedData();

    // File names
    const std::string USERS_FILE = "users.txt";
    const std::string COURTS_FILE = "courts.txt";
    const std::string RESERVATIONS_FILE = "reservations.txt";
    const std::string PURCHASES_FILE = "purchases.txt";

    // Internal Helpers
    void ensureFilesExist();
    void loadUsers();
    void loadCourts();
    void loadReservations();
    void loadPurchases();

public:
    SystemEngine();
    
    // Core Data Initialization
    void initDefaultData();
    void seedSampleData();
    void resetSystem();

    // File Saving Actions
    void saveUsers();
    void saveCourts();
    void saveReservations();
    void savePurchases();

    // User Operations
    std::shared_ptr<User> login(const std::string& username, const std::string& password);
    bool registerCustomer(const std::string& username, const std::string& password);
    bool userExists(const std::string& username) const;

    // Court Accessors
    std::vector<std::shared_ptr<Court>> getCourts() const { return courts; }
    std::shared_ptr<Court> getCourtById(int courtId) const;
    void toggleCourtMaintenance(int courtId, bool inMaintenance);

    // Booking & Validation Logic
    bool isSlotAvailable(const std::string& dateStr, int hour, int courtId) const;
    bool makeBooking(const std::string& username, const std::string& dateStr, int hour, int courtId, const std::string& phone, double& outPrice);
    bool cancelBooking(const std::string& bookingId, const std::string& username, bool isAdmin, std::string& outMessage);
    
    std::vector<Reservation> getBookingsByCustomer(const std::string& username) const;
    std::vector<Reservation> getAllBookings() const { return bookings; }

    // Purchase Logic
    bool makePurchase(const std::string& username, int itemChoice, int quantity, double& outTotalPrice);
    std::vector<Purchase> getPurchasesByCustomer(const std::string& username) const;
    std::vector<Purchase> getAllPurchases() const { return purchases; }
    
    // Utility helpers
    bool isWeekend(const std::string& dateStr) const;
    bool isValidDateFormat(const std::string& dateStr) const;
    bool isValidPhoneFormat(const std::string& phoneStr) const;
    std::string getTodayDateStr() const;

    // Admin Reports & Statistics
    void getStatistics(double& outTotalRevenue, double& outBallRevenue, int& outActiveBookingsCount, int& outCancelledCount, std::vector<std::pair<std::string, int>>& courtUtil, std::vector<std::pair<std::string, int>>& ballSales) const;
};

#endif // SYSTEM_ENGINE_H
