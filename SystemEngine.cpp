#include "SystemEngine.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <ctime>
#include <cstdio>
#include <map>

// Helper to trim whitespaces from a string
static std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

SystemEngine::SystemEngine() {
    ensureFilesExist();
    loadUsers();
    loadCourts();
    loadReservations();
    loadPurchases();
    initDefaultData();
}

void SystemEngine::ensureFilesExist() {
    // Opening in append mode and closing creates the file if missing
    std::ofstream f1(USERS_FILE, std::ios::app);
    std::ofstream f2(COURTS_FILE, std::ios::app);
    std::ofstream f3(RESERVATIONS_FILE, std::ios::app);
    std::ofstream f4(PURCHASES_FILE, std::ios::app);
}

void SystemEngine::initDefaultData() {
    // 1. Add Default Admin Account if users empty
    if (users.empty()) {
        users.push_back(std::make_shared<Admin>("admin", "admin"));
        saveUsers();
    }

    // 2. Add Default Courts if courts empty
    if (courts.empty()) {
        courts.push_back(std::make_shared<StandardCourt>(1, "場地 A (一號標準場)", 300.0));
        courts.push_back(std::make_shared<StandardCourt>(2, "場地 B (二號標準場)", 300.0));
        courts.push_back(std::make_shared<PremiumCourt>(3, "場地 C (三號冷氣VIP場)", 500.0, 100.0));
        courts.push_back(std::make_shared<PremiumCourt>(4, "場地 D (四號冷氣VIP場)", 500.0, 150.0));
        saveCourts();
    }
}

// --- File Reading (Input) ---

void SystemEngine::loadUsers() {
    users.clear();
    std::ifstream file(USERS_FILE);
    if (!file.is_open()) return;

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string uname, pwd, role;
        
        if (std::getline(ss, uname, ':') &&
            std::getline(ss, pwd, ':') &&
            std::getline(ss, role, ':')) {
            
            uname = trim(uname);
            pwd = trim(pwd);
            role = trim(role);
            
            if (role == "admin") {
                users.push_back(std::make_shared<Admin>(uname, pwd));
            } else {
                users.push_back(std::make_shared<Customer>(uname, pwd));
            }
        }
    }
}

void SystemEngine::loadCourts() {
    courts.clear();
    std::ifstream file(COURTS_FILE);
    if (!file.is_open()) return;

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string idStr, type, name, basePriceStr, maintStr;
        
        if (std::getline(ss, idStr, ':') &&
            std::getline(ss, type, ':') &&
            std::getline(ss, name, ':') &&
            std::getline(ss, basePriceStr, ':') &&
            std::getline(ss, maintStr, ':')) {
            
            int id = std::stoi(trim(idStr));
            type = trim(type);
            name = trim(name);
            double basePrice = std::stod(trim(basePriceStr));
            bool isMaint = (trim(maintStr) == "1");

            if (type == "Premium") {
                // Read optional extra column for premium amenity fee if present, otherwise default to 100
                double fee = 100.0;
                std::string feeStr;
                if (std::getline(ss, feeStr, ':')) {
                    fee = std::stod(trim(feeStr));
                }
                courts.push_back(std::make_shared<PremiumCourt>(id, name, basePrice, fee, isMaint));
            } else {
                courts.push_back(std::make_shared<StandardCourt>(id, name, basePrice, isMaint));
            }
        }
    }
}

void SystemEngine::loadReservations() {
    bookings.clear();
    std::ifstream file(RESERVATIONS_FILE);
    if (!file.is_open()) return;

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        std::stringstream ss(line);
        Reservation res;
        std::string idStr, hourStr, courtIdStr, priceStr;

        if (std::getline(ss, res.id, ':') &&
            std::getline(ss, res.date, ':') &&
            std::getline(ss, hourStr, ':') &&
            std::getline(ss, courtIdStr, ':') &&
            std::getline(ss, res.courtName, ':') &&
            std::getline(ss, res.username, ':') &&
            std::getline(ss, priceStr, ':') &&
            std::getline(ss, res.status, ':') &&
            std::getline(ss, res.phone, ':') &&
            std::getline(ss, res.createdAt, ':')) {

            res.id = trim(res.id);
            res.date = trim(res.date);
            res.hour = std::stoi(trim(hourStr));
            res.courtId = std::stoi(trim(courtIdStr));
            res.courtName = trim(res.courtName);
            res.username = trim(res.username);
            res.price = std::stod(trim(priceStr));
            res.status = trim(res.status);
            res.phone = trim(res.phone);
            res.createdAt = trim(res.createdAt);

            bookings.push_back(res);
        }
    }
}

// --- File Writing (Output) ---

void SystemEngine::saveUsers() {
    std::ofstream file(USERS_FILE);
    if (!file.is_open()) return;

    for (const auto& u : users) {
        file << u->getUsername() << ":" << u->getPassword() << ":" << u->getRole() << "\n";
    }
}

void SystemEngine::saveCourts() {
    std::ofstream file(COURTS_FILE);
    if (!file.is_open()) return;

    for (const auto& c : courts) {
        file << c->getId() << ":"
             << c->getType() << ":"
             << c->getName() << ":"
             << c->getBasePrice() << ":"
             << (c->isUnderMaintenance() ? "1" : "0");
             
        if (c->getType() == "Premium") {
            // Downcast to PremiumCourt to save amenity fee
            auto pc = std::dynamic_pointer_cast<PremiumCourt>(c);
            if (pc) {
                file << ":" << pc->getAmenityFee();
            }
        }
        file << "\n";
    }
}

void SystemEngine::saveReservations() {
    std::ofstream file(RESERVATIONS_FILE);
    if (!file.is_open()) return;

    for (const auto& r : bookings) {
        file << r.id << ":"
             << r.date << ":"
             << r.hour << ":"
             << r.courtId << ":"
             << r.courtName << ":"
             << r.username << ":"
             << r.price << ":"
             << r.status << ":"
             << r.phone << ":"
             << r.createdAt << "\n";
    }
}

void SystemEngine::loadPurchases() {
    purchases.clear();
    std::ifstream file(PURCHASES_FILE);
    if (!file.is_open()) return;

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        std::stringstream ss(line);
        Purchase p;
        std::string qtyStr, unitPriceStr, totalPriceStr;

        if (std::getline(ss, p.id, ':') &&
            std::getline(ss, p.username, ':') &&
            std::getline(ss, p.itemName, ':') &&
            std::getline(ss, qtyStr, ':') &&
            std::getline(ss, unitPriceStr, ':') &&
            std::getline(ss, totalPriceStr, ':') &&
            std::getline(ss, p.date, ':') &&
            std::getline(ss, p.createdAt, ':')) {

            p.id = trim(p.id);
            p.username = trim(p.username);
            p.itemName = trim(p.itemName);
            p.quantity = std::stoi(trim(qtyStr));
            p.unitPrice = std::stod(trim(unitPriceStr));
            p.totalPrice = std::stod(trim(totalPriceStr));
            p.date = trim(p.date);
            p.createdAt = trim(p.createdAt);

            purchases.push_back(p);
        }
    }
}

void SystemEngine::savePurchases() {
    std::ofstream file(PURCHASES_FILE);
    if (!file.is_open()) return;

    for (const auto& p : purchases) {
        file << p.id << ":"
             << p.username << ":"
             << p.itemName << ":"
             << p.quantity << ":"
             << p.unitPrice << ":"
             << p.totalPrice << ":"
             << p.date << ":"
             << p.createdAt << "\n";
    }
}

// --- User Authorization ---

std::shared_ptr<User> SystemEngine::login(const std::string& username, const std::string& password) {
    // Reload users from file in case registration happened elsewhere
    loadUsers();
    
    // Let's verify password. Wait, since our loadUsers loads from file:
    // Let's check: did we save actual passwords in users.txt? Yes, format is username:password:role.
    // In SystemEngine::loadUsers we did:
    // `std::getline(ss, uname, ':') && std::getline(ss, pwd, ':') && std::getline(ss, role, ':')`
    // So the password is loaded into `pwd` correctly!
    // When creating `User` object:
    // `users.push_back(std::make_shared<Customer>(uname, pwd))` or `Admin(uname, pwd)`.
    // So `User` constructor gets the correct password.
    // Now let's loop and verify.
    for (const auto& u : users) {
        if (u->getUsername() == username && u->verifyPassword(password)) {
            return u;
        }
    }
    return nullptr;
}

bool SystemEngine::registerCustomer(const std::string& username, const std::string& password) {
    loadUsers();
    if (userExists(username)) return false;

    users.push_back(std::make_shared<Customer>(username, password));
    
    // Save updated users list to file
    
    // Let's call saveUsers() which we will implement below.
    saveUsers();
    return true;
}

bool SystemEngine::userExists(const std::string& username) const {
    for (const auto& u : users) {
        if (u->getUsername() == username) return true;
    }
    return false;
}

// --- Court Management ---

std::shared_ptr<Court> SystemEngine::getCourtById(int courtId) const {
    for (const auto& c : courts) {
        if (c->getId() == courtId) return c;
    }
    return nullptr;
}

void SystemEngine::toggleCourtMaintenance(int courtId, bool inMaintenance) {
    auto court = getCourtById(courtId);
    if (court) {
        court->setUnderMaintenance(inMaintenance);
        saveCourts();
    }
}

// --- Booking Engine ---

bool SystemEngine::isSlotAvailable(const std::string& dateStr, int hour, int courtId) const {
    auto court = getCourtById(courtId);
    if (!court || court->isUnderMaintenance()) return false;

    for (const auto& b : bookings) {
        if (b.courtId == courtId && b.date == dateStr && b.hour == hour && b.status == "Active") {
            return false; // occupied
        }
    }
    return true;
}

bool SystemEngine::makeBooking(const std::string& username, const std::string& dateStr, int hour, int courtId, const std::string& phone, double& outPrice) {
    if (!isSlotAvailable(dateStr, hour, courtId)) return false;
    
    auto court = getCourtById(courtId);
    if (!court) return false;

    bool weekend = isWeekend(dateStr);
    double price = court->getPrice(hour, weekend);
    outPrice = price;

    // Create unique ID using timestamp and random number
    std::time_t t = std::time(nullptr);
    std::stringstream ssId;
    ssId << "BK-" << (t % 100000) << "-" << courtId << "-" << hour;

    char timestampBuf[80];
    std::tm* now = std::localtime(&t);
    std::strftime(timestampBuf, sizeof(timestampBuf), "%Y-%m-%d %H:%M:%S", now);

    Reservation res;
    res.id = ssId.str();
    res.date = dateStr;
    res.hour = hour;
    res.courtId = courtId;
    res.courtName = court->getName();
    res.username = username;
    res.price = price;
    res.status = "Active";
    res.phone = phone;
    res.createdAt = std::string(timestampBuf);

    bookings.push_back(res);
    saveReservations();
    return true;
}

bool SystemEngine::cancelBooking(const std::string& bookingId, const std::string& username, bool isAdmin, std::string& outMessage) {
    for (auto& b : bookings) {
        if (b.id == bookingId) {
            if (b.status == "Cancelled") {
                outMessage = "此預約先前已經被取消。";
                return false;
            }
            if (!isAdmin && b.username != username) {
                outMessage = "權限不足，您只能取消自己的預約。";
                return false;
            }
            
            // Check if reservation date has already passed
            std::string today = getTodayDateStr();
            if (b.date < today) {
                outMessage = "此預約日期已過期，無法取消。";
                return false;
            }

            b.status = "Cancelled";
            saveReservations();
            outMessage = "成功取消預約！";
            return true;
        }
    }
    outMessage = "找不到此預約編號。";
    return false;
}

std::vector<Reservation> SystemEngine::getBookingsByCustomer(const std::string& username) const {
    std::vector<Reservation> result;
    for (const auto& b : bookings) {
        if (b.username == username) {
            result.push_back(b);
        }
    }
    return result;
}

bool SystemEngine::makePurchase(const std::string& username, int itemChoice, int quantity, double& outTotalPrice) {
    if (quantity <= 0) return false;

    std::string itemName;
    double unitPrice = 0.0;

    if (itemChoice == 1) {
        itemName = "標準練習尼龍球 (Standard Nylon)";
        unitPrice = 40.0;
    } else if (itemChoice == 2) {
        itemName = "訓練級鴨毛球 (Training Feather)";
        unitPrice = 60.0;
    } else if (itemChoice == 3) {
        itemName = "比賽級鵝毛球 (Premium Goose Feather)";
        unitPrice = 80.0;
    } else {
        return false;
    }

    double totalPrice = unitPrice * quantity;
    outTotalPrice = totalPrice;

    std::time_t t = std::time(nullptr);
    std::stringstream ssId;
    ssId << "PUR-" << (t % 100000) << "-" << quantity;

    char timestampBuf[80];
    std::tm* now = std::localtime(&t);
    std::strftime(timestampBuf, sizeof(timestampBuf), "%Y-%m-%d %H:%M:%S", now);

    Purchase p;
    p.id = ssId.str();
    p.username = username;
    p.itemName = itemName;
    p.quantity = quantity;
    p.unitPrice = unitPrice;
    p.totalPrice = totalPrice;
    p.date = getTodayDateStr();
    p.createdAt = std::string(timestampBuf);

    purchases.push_back(p);
    savePurchases();
    return true;
}

std::vector<Purchase> SystemEngine::getPurchasesByCustomer(const std::string& username) const {
    std::vector<Purchase> result;
    for (const auto& p : purchases) {
        if (p.username == username) {
            result.push_back(p);
        }
    }
    return result;
}

// --- Date and String Utilities ---

bool SystemEngine::isWeekend(const std::string& dateStr) const {
    int year = 0, month = 0, day = 0;
    if (std::sscanf(dateStr.c_str(), "%d-%d-%d", &year, &month, &day) != 3) {
        return false;
    }
    
    std::tm time_in = {0};
    time_in.tm_year = year - 1900;
    time_in.tm_mon = month - 1;
    time_in.tm_mday = day;
    
    std::time_t temp = std::mktime(&time_in);
    if (temp == -1) return false;
    
    const std::tm* time_out = std::localtime(&temp);
    if (time_out == nullptr) return false;
    
    // 0 = Sunday, 6 = Saturday
    return (time_out->tm_wday == 0 || time_out->tm_wday == 6);
}

bool SystemEngine::isValidDateFormat(const std::string& dateStr) const {
    if (dateStr.length() != 10) return false;
    if (dateStr[4] != '-' || dateStr[7] != '-') return false;
    
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(dateStr[i])) return false;
    }

    int year = 0, month = 0, day = 0;
    std::sscanf(dateStr.c_str(), "%d-%d-%d", &year, &month, &day);

    if (year < 2026 || year > 2030) return false; // Lock to reasonable timeframe
    if (month < 1 || month > 12) return false;
    if (day < 1 || day > 31) return false;

    // Check specific days in months
    int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    
    // Leap year check
    if (month == 2) {
        bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        if (isLeap) daysInMonth[1] = 29;
    }

    return day <= daysInMonth[month - 1];
}

bool SystemEngine::isValidPhoneFormat(const std::string& phoneStr) const {
    if (phoneStr.length() != 10) return false;
    if (phoneStr[0] != '0' || phoneStr[1] != '9') return false;
    
    for (char c : phoneStr) {
        if (!std::isdigit(c)) return false;
    }
    return true;
}

std::string SystemEngine::getTodayDateStr() const {
    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    char buf[20];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", now);
    return std::string(buf);
}

// --- Admin Analytics Reports ---

void SystemEngine::getStatistics(double& outTotalRevenue, double& outBallRevenue, int& outActiveBookingsCount, int& outCancelledCount, std::vector<std::pair<std::string, int>>& courtUtil, std::vector<std::pair<std::string, int>>& ballSales) const {
    outTotalRevenue = 0;
    outBallRevenue = 0;
    outActiveBookingsCount = 0;
    outCancelledCount = 0;
    courtUtil.clear();
    ballSales.clear();

    std::map<std::string, int> courtCounts;
    for (const auto& c : courts) {
        courtCounts[c->getName()] = 0;
    }

    for (const auto& b : bookings) {
        if (b.status == "Active") {
            outActiveBookingsCount++;
            outTotalRevenue += b.price;
            courtCounts[b.courtName]++;
        } else if (b.status == "Cancelled") {
            outCancelledCount++;
        }
    }

    for (const auto& entry : courtCounts) {
        courtUtil.push_back({entry.first, entry.second});
    }

    std::map<std::string, int> ballCounts;
    ballCounts["標準練習尼龍球 (Standard Nylon)"] = 0;
    ballCounts["訓練級鴨毛球 (Training Feather)"] = 0;
    ballCounts["比賽級鵝毛球 (Premium Goose Feather)"] = 0;

    for (const auto& p : purchases) {
        outBallRevenue += p.totalPrice;
        ballCounts[p.itemName] += p.quantity;
    }

    outTotalRevenue += outBallRevenue;

    for (const auto& entry : ballCounts) {
        ballSales.push_back({entry.first, entry.second});
    }
}std::string SystemEngine::getRelativeDateStr(int offsetDays) const {
    std::time_t t = std::time(nullptr);
    t += offsetDays * 24 * 60 * 60;
    std::tm* d = std::localtime(&t);
    char buf[20];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", d);
    return std::string(buf);
}

void SystemEngine::loadSeedData() {
    std::string today = getTodayDateStr();
    std::string tomorrow = getRelativeDateStr(1);
    std::string yesterday = getRelativeDateStr(-1);

    if (!userExists("customer1")) {
        users.push_back(std::make_shared<Customer>("customer1", "123456"));
    }
    if (!userExists("customer2")) {
        users.push_back(std::make_shared<Customer>("customer2", "123456"));
    }
    saveUsers();

    bookings.clear();

    Reservation r1;
    r1.id = "BK-SAMPLE-01";
    r1.date = today;
    r1.hour = 9;
    r1.courtId = 1;
    r1.courtName = getCourtById(1)->getName();
    r1.username = "customer1";
    r1.price = getCourtById(1)->getPrice(9, isWeekend(today));
    r1.status = "Active";
    r1.phone = "0911222333";
    r1.createdAt = today + " 08:30:00";
    bookings.push_back(r1);

    Reservation r2;
    r2.id = "BK-SAMPLE-02";
    r2.date = today;
    r2.hour = 10;
    r2.courtId = 1;
    r2.courtName = getCourtById(1)->getName();
    r2.username = "customer1";
    r2.price = getCourtById(1)->getPrice(10, isWeekend(today));
    r2.status = "Active";
    r2.phone = "0911222333";
    r2.createdAt = today + " 08:30:00";
    bookings.push_back(r2);

    Reservation r3;
    r3.id = "BK-SAMPLE-03";
    r3.date = today;
    r3.hour = 18;
    r3.courtId = 2;
    r3.courtName = getCourtById(2)->getName();
    r3.username = "customer2";
    r3.price = getCourtById(2)->getPrice(18, isWeekend(today));
    r3.status = "Active";
    r3.phone = "0988777666";
    r3.createdAt = today + " 10:15:00";
    bookings.push_back(r3);

    Reservation r4;
    r4.id = "BK-SAMPLE-04";
    r4.date = today;
    r4.hour = 14;
    r4.courtId = 3;
    r4.courtName = getCourtById(3)->getName();
    r4.username = "customer1";
    r4.price = getCourtById(3)->getPrice(14, isWeekend(today));
    r4.status = "Active";
    r4.phone = "0922333444";
    r4.createdAt = today + " 11:00:00";
    bookings.push_back(r4);

    Reservation r5;
    r5.id = "BK-SAMPLE-05";
    r5.date = tomorrow;
    r5.hour = 19;
    r5.courtId = 4;
    r5.courtName = getCourtById(4)->getName();
    r5.username = "customer2";
    r5.price = getCourtById(4)->getPrice(19, isWeekend(tomorrow));
    r5.status = "Active";
    r5.phone = "0955666777";
    r5.createdAt = today + " 12:45:00";
    bookings.push_back(r5);

    Reservation r6;
    r6.id = "BK-SAMPLE-06";
    r6.date = today;
    r6.hour = 16;
    r6.courtId = 1;
    r6.courtName = getCourtById(1)->getName();
    r6.username = "customer1";
    r6.price = getCourtById(1)->getPrice(16, isWeekend(today));
    r6.status = "Cancelled";
    r6.phone = "0966555444";
    r6.createdAt = today + " 09:00:00";
    bookings.push_back(r6);

    Reservation r7;
    r7.id = "BK-SAMPLE-07";
    r7.date = yesterday;
    r7.hour = 8;
    r7.courtId = 3;
    r7.courtName = getCourtById(3)->getName();
    r7.username = "customer2";
    r7.price = getCourtById(3)->getPrice(8, isWeekend(yesterday));
    r7.status = "Active";
    r7.phone = "0933444555";
    r7.createdAt = yesterday + " 07:15:00";
    bookings.push_back(r7);

    saveReservations();
}

void SystemEngine::seedSampleData() {
    loadSeedData();
}

void SystemEngine::resetSystem() {
    bookings.clear();
    purchases.clear();
    for (auto& c : courts) {
        c->setUnderMaintenance(false);
    }
    users.clear();
    users.push_back(std::make_shared<Admin>("admin", "admin"));
    saveUsers();
    saveCourts();
    saveReservations();
    savePurchases();
}
