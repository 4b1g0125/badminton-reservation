#include "SystemEngine.h"
#include <iostream>
#include <string>
#include <iomanip>
#include <vector>
#include <memory>
#include <algorithm>

// --- Helper Functions for CLI Layout & Validation ---

void printHeader(const std::string& title) {
    std::cout << "\n==================================================\n";
    std::cout << "       " << title << "\n";
    std::cout << "==================================================\n";
}

void printDivider() {
    std::cout << "--------------------------------------------------\n";
}

std::string getStringInput(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    // Trim whitespaces
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, (last - first + 1));
}

int getIntInput(const std::string& prompt) {
    while (true) {
        std::string line = getStringInput(prompt);
        if (line.empty()) continue;
        try {
            return std::stoi(line);
        } catch (...) {
            std::cout << "⚠️  輸入無效，請輸入一個整數數字！\n";
        }
    }
}

// Convert slot hour integer to a readable string
std::string getHourLabel(int hour) {
    if (hour < 10) {
        return "0" + std::to_string(hour) + ":00-" + (hour + 1 < 10 ? "0" : "") + std::to_string(hour + 1) + ":00";
    }
    return std::to_string(hour) + ":00-" + std::to_string(hour + 1) + ":00";
}

// Renders a neat ASCII scheduler table for a target date
void displaySchedulerGrid(const SystemEngine& engine, const std::string& dateStr) {
    printHeader("場地預約狀況一覽表 (" + dateStr + ")");
    
    bool weekend = engine.isWeekend(dateStr);
    std::cout << "⚠️  計費提示：" << (weekend ? "【今日為週末全天尖峰 NT$500起】" : "【今日為平日，17點後為尖峰時段】") << "\n\n";

    auto courts = engine.getCourts();
    
    // Header Row
    std::cout << std::left << std::setw(15) << "時段 \\ 場地";
    for (const auto& court : courts) {
        // Truncate name to display neatly in table headers
        std::string colName = court->getName().substr(0, 15);
        std::cout << " | " << std::left << std::setw(18) << colName;
    }
    std::cout << "\n";
    
    std::cout << std::string(95, '-') << "\n";

    // Data Rows (08:00 - 22:00)
    for (int hour = 8; hour <= 21; ++hour) {
        std::cout << std::left << std::setw(15) << getHourLabel(hour);
        
        for (const auto& court : courts) {
            std::cout << " | ";
            if (court->isUnderMaintenance()) {
                std::cout << std::left << std::setw(18) << "⚠️  [保養維護中]";
            } else {
                bool available = engine.isSlotAvailable(dateStr, hour, court->getId());
                if (available) {
                    double price = court->getPrice(hour, weekend);
                    std::string priceStr = "🟢 可預約($" + std::to_string(static_cast<int>(price)) + ")";
                    std::cout << std::left << std::setw(18) << priceStr;
                } else {
                    std::cout << std::left << std::setw(18) << "🔴 [已被租借]";
                }
            }
        }
        std::cout << "\n";
    }
    std::cout << std::string(95, '-') << "\n";
}

// --- Menu Handlers ---

void handleCustomerMenu(SystemEngine& engine, std::shared_ptr<User> loggedInUser) {
    std::string username = loggedInUser->getUsername();
    
    while (true) {
        printHeader("球友會員選單 - 歡迎 " + username);
        std::cout << "1. 查詢特定日期場地狀況 (ASCII 課表)\n";
        std::cout << "2. 進行場地預約租借\n";
        std::cout << "3. 查詢我的預約紀錄\n";
        std::cout << "4. 取消場地預約\n";
        std::cout << "5. 購買羽球\n";
        std::cout << "6. 查詢我的購買紀錄\n";
        std::cout << "7. 登出系統\n";
        printDivider();
        
        int choice = getIntInput("請輸入選單編號 (1-7): ");
        
        if (choice == 1) {
            std::string date = getStringInput("請輸入欲查詢日期 (格式: YYYY-MM-DD，按 Enter 預設今日): ");
            if (date.empty()) {
                date = engine.getTodayDateStr();
            }
            if (!engine.isValidDateFormat(date)) {
                std::cout << "⚠️  日期格式錯誤，請使用 YYYY-MM-DD 格式 (如: 2026-06-18)！\n";
                continue;
            }
            displaySchedulerGrid(engine, date);
            
        } else if (choice == 2) {
            std::string date = getStringInput("請輸入預約日期 (格式: YYYY-MM-DD): ");
            if (!engine.isValidDateFormat(date)) {
                std::cout << "⚠️  日期格式錯誤，請使用 YYYY-MM-DD 格式！\n";
                continue;
            }
            
            // Check if date is in the past
            std::string today = engine.getTodayDateStr();
            if (date < today) {
                std::cout << "⚠️  預約失敗：無法預約過去的日期！\n";
                continue;
            }

            // Print the grid for reference
            displaySchedulerGrid(engine, date);

            int courtId = getIntInput("請輸入場地代碼 (1-4): ");
            auto court = engine.getCourtById(courtId);
            if (!court) {
                std::cout << "⚠️  查無此場地代碼，請重新輸入！\n";
                continue;
            }
            if (court->isUnderMaintenance()) {
                std::cout << "⚠️  此場地目前保養維護中，暫停租借！\n";
                continue;
            }

            int hour = getIntInput("請輸入預約起始時間 (輸入小時 8-21，例如 18 代表 18:00-19:00): ");
            if (hour < 8 || hour > 21) {
                std::cout << "⚠️  時段超出營業範圍！本館營業時間為 08:00 至 22:00。\n";
                continue;
            }

            // If reservation is for today, prevent booking past hours
            if (date == today) {
                std::time_t t = std::time(nullptr);
                std::tm* now = std::localtime(&t);
                if (now->tm_hour >= hour) {
                    std::cout << "⚠️  預約失敗：該時段已過期！\n";
                    continue;
                }
            }

            std::string phone = getStringInput("請輸入聯絡手機號碼 (10碼，例如 0912345678): ");
            if (!engine.isValidPhoneFormat(phone)) {
                std::cout << "⚠️  手機號碼格式錯誤！必須為 09 開頭的 10 位數字。\n";
                continue;
            }

            double price = 0;
            if (engine.makeBooking(username, date, hour, courtId, phone, price)) {
                std::cout << "\n🎉  恭喜您，場地預約成功！\n";
                std::cout << "=======================================\n";
                std::cout << "        預 約 收 據 憑 證\n";
                std::cout << "=======================================\n";
                std::cout << "租借日期: " << date << "\n";
                std::cout << "租借時段: " << getHourLabel(hour) << "\n";
                std::cout << "租借場地: " << court->getName() << " (" << court->getType() << ")\n";
                std::cout << "租借金額: NT$ " << static_cast<int>(price) << " 元\n";
                std::cout << "聯絡手機: " << phone << "\n";
                std::cout << "=======================================\n";
            } else {
                std::cout << "❌  預約失敗：該時段已被預訂或場地進行保養中！\n";
            }
            
        } else if (choice == 3) {
            auto myBookings = engine.getBookingsByCustomer(username);
            if (myBookings.empty()) {
                std::cout << "ℹ️  您目前沒有任何租借預約紀錄。\n";
                continue;
            }

            printHeader("您的場地預約紀錄");
            std::cout << "📊 您目前共有 " << myBookings.size() << " 筆預約紀錄。\n\n";
            std::cout << std::left << std::setw(15) << "預約編號" 
                      << " | " << std::left << std::setw(12) << "預約日期"
                      << " | " << std::left << std::setw(13) << "時段"
                      << " | " << std::left << std::setw(22) << "場地名稱"
                      << " | " << std::left << std::setw(8) << "金額"
                      << " | " << std::left << std::setw(10) << "狀態" << "\n";
            std::cout << std::string(90, '-') << "\n";

            for (const auto& b : myBookings) {
                std::string statusText = (b.status == "Active") ? "🟢 已預訂" : "🔴 已取消";
                std::cout << std::left << std::setw(15) << b.id
                          << " | " << std::left << std::setw(12) << b.date
                          << " | " << std::left << std::setw(13) << getHourLabel(b.hour).substr(0, 5) // Show start hour
                          << " | " << std::left << std::setw(22) << b.courtName.substr(0, 22)
                          << " | " << std::left << std::setw(8) << static_cast<int>(b.price)
                          << " | " << std::left << std::setw(10) << statusText << "\n";
            }
            std::cout << std::string(90, '-') << "\n";

        } else if (choice == 4) {
            std::string bookingId = getStringInput("請輸入欲取消的預約編號: ");
            if (bookingId.empty()) continue;

            std::string outMsg;
            if (engine.cancelBooking(bookingId, username, false, outMsg)) {
                std::cout << "🎉  " << outMsg << "\n";
            } else {
                std::cout << "❌  取消失敗：" << outMsg << "\n";
            }

        } else if (choice == 5) {
            printHeader("購買羽球");
            std::cout << "1. 標準練習尼龍球 (Standard Nylon)   - NT$ 40  / 顆\n";
            std::cout << "2. 訓練級鴨毛球 (Training Feather)      - NT$ 60  / 顆\n";
            std::cout << "3. 比賽級鵝毛球 (Premium Goose Feather) - NT$ 80  / 顆\n";
            printDivider();
            
            int itemChoice = getIntInput("請輸入欲購買的羽球品項編號 (1-3): ");
            if (itemChoice < 1 || itemChoice > 3) {
                std::cout << "⚠️  無效的品項編號！\n";
                continue;
            }
            
            int qty = getIntInput("請輸入欲購買的數量: ");
            if (qty <= 0) {
                std::cout << "⚠️  購買數量必須大於 0！\n";
                continue;
            }
            
            double unitPrice = (itemChoice == 1) ? 40.0 : ((itemChoice == 2) ? 60.0 : 80.0);
            double total = unitPrice * qty;
            std::cout << "💡 總金額預計為: NT$ " << static_cast<int>(total) << " 元。\n";
            std::string confirm = getStringInput("確定要購買嗎？(Y/N): ");
            if (confirm == "Y" || confirm == "y") {
                double actualTotal = 0.0;
                if (engine.makePurchase(username, itemChoice, qty, actualTotal)) {
                    std::cout << "\n🎉  購買成功！已扣款/計入帳單。\n";
                    std::cout << "=======================================\n";
                    std::cout << "        羽 球 購 買 明 細 收 據\n";
                    std::cout << "=======================================\n";
                    std::cout << "購買會員: " << username << "\n";
                    std::cout << "購買品項: " << ((itemChoice == 1) ? "標準練習尼龍球" : ((itemChoice == 2) ? "訓練級鴨毛球" : "比賽級鵝毛球")) << "\n";
                    std::cout << "購買數量: " << qty << " 顆\n";
                    std::cout << "單價金額: NT$ " << static_cast<int>(unitPrice) << " 元\n";
                    std::cout << "總計金額: NT$ " << static_cast<int>(actualTotal) << " 元\n";
                    std::cout << "=======================================\n";
                } else {
                    std::cout << "❌  購買失敗：系統內部錯誤！\n";
                }
            } else {
                std::cout << "ℹ️  已取消購買。\n";
            }
            
        } else if (choice == 6) {
            auto myPurchases = engine.getPurchasesByCustomer(username);
            if (myPurchases.empty()) {
                std::cout << "ℹ️  您目前沒有任何購買羽球的紀錄。\n";
                continue;
            }
            
            printHeader("您的羽球購買紀錄");
            std::cout << "📊 您目前共有 " << myPurchases.size() << " 筆購買紀錄。\n\n";
            std::cout << std::left << std::setw(15) << "購買編號" 
                      << " | " << std::left << std::setw(12) << "購買日期"
                      << " | " << std::left << std::setw(28) << "品項名稱"
                      << " | " << std::left << std::setw(6) << "數量"
                      << " | " << std::left << std::setw(8) << "單價"
                      << " | " << std::left << std::setw(8) << "總價" << "\n";
            std::cout << std::string(90, '-') << "\n";
            
            for (const auto& p : myPurchases) {
                std::cout << std::left << std::setw(15) << p.id
                          << " | " << std::left << std::setw(12) << p.date
                          << " | " << std::left << std::setw(28) << p.itemName
                          << " | " << std::left << std::setw(6) << p.quantity
                          << " | " << std::left << std::setw(8) << static_cast<int>(p.unitPrice)
                          << " | " << std::left << std::setw(8) << static_cast<int>(p.totalPrice) << "\n";
            }
            std::cout << std::string(90, '-') << "\n";
            
        } else if (choice == 7) {
            std::cout << "👋  已成功登出會員系統。\n";
            break;
        } else {
            std::cout << "⚠️  請輸入 1 至 7 之間的選項編號！\n";
        }
    }
}

void handleAdminMenu(SystemEngine& engine) {
    while (true) {
        printHeader("系統管理員選單");
        std::cout << "1. 檢視全館所有預約紀錄\n";
        std::cout << "2. 檢視營收分析與場地使用統計\n";
        std::cout << "3. 控制場地保養維修狀態\n";
        std::cout << "4. 匯入預設模擬演示數據\n";
        std::cout << "5. 清空系統數據並還原\n";
        std::cout << "6. 登出系統\n";
        printDivider();

        int choice = getIntInput("請輸入管理功能編號 (1-6): ");

        if (choice == 1) {
            auto allBookings = engine.getAllBookings();
            if (allBookings.empty()) {
                std::cout << "ℹ️  系統目前沒有任何預約紀錄。\n";
                continue;
            }

            printHeader("全系統場地預約總表");
            std::cout << std::left << std::setw(15) << "預約編號"
                      << " | " << std::left << std::setw(11) << "預訂日期"
                      << " | " << std::left << std::setw(12) << "時段"
                      << " | " << std::left << std::setw(22) << "場地"
                      << " | " << std::left << std::setw(10) << "預訂人"
                      << " | " << std::left << std::setw(8) << "金額"
                      << " | " << std::left << std::setw(10) << "狀態" << "\n";
            std::cout << std::string(98, '-') << "\n";

            for (const auto& b : allBookings) {
                std::string statusText = (b.status == "Active") ? "🟢 正常" : "🔴 已取消";
                std::cout << std::left << std::setw(15) << b.id
                          << " | " << std::left << std::setw(11) << b.date
                          << " | " << std::left << std::setw(12) << getHourLabel(b.hour).substr(0, 5)
                          << " | " << std::left << std::setw(22) << b.courtName.substr(0, 22)
                          << " | " << std::left << std::setw(10) << b.username
                          << " | " << std::left << std::setw(8) << static_cast<int>(b.price)
                          << " | " << std::left << std::setw(10) << statusText << "\n";
            }
            std::cout << std::string(98, '-') << "\n";

        } else if (choice == 2) {
            double totalRevenue = 0.0;
            double ballRevenue = 0.0;
            int activeCount = 0;
            int cancelledCount = 0;
            std::vector<std::pair<std::string, int>> courtUtil;
            std::vector<std::pair<std::string, int>> ballSales;

            engine.getStatistics(totalRevenue, ballRevenue, activeCount, cancelledCount, courtUtil, ballSales);

            printHeader("場地經營數據分析與統計");
            std::cout << "📈  有效預約筆數： " << activeCount << " 筆\n";
            std::cout << "❌  取消預約筆數： " << cancelledCount << " 筆\n";
            std::cout << "🏟️  場地租借營收： NT$ " << static_cast<int>(totalRevenue - ballRevenue) << " 元\n";
            std::cout << "🏸  羽球銷售營收： NT$ " << static_cast<int>(ballRevenue) << " 元\n";
            std::cout << "💰  累計總營業額： NT$ " << static_cast<int>(totalRevenue) << " 元\n";
            printDivider();
            
            std::cout << "🏟️  各場地預約熱度分佈 (按有效預約次數統計)：\n";
            for (const auto& util : courtUtil) {
                std::cout << "   - " << std::left << std::setw(24) << util.first 
                          << " : " << util.second << " 次租借";
                
                // Print a small visual bar
                std::cout << "  [";
                for (int i = 0; i < util.second; ++i) std::cout << "■";
                std::cout << "]\n";
            }
            printDivider();

            std::cout << "🏸  各品項羽球銷售統計：\n";
            for (const auto& sale : ballSales) {
                std::cout << "   - " << std::left << std::setw(28) << sale.first 
                          << " : " << sale.second << " 顆\n";
            }
            printDivider();

        } else if (choice == 3) {
            printHeader("場地狀態控制面板");
            auto courts = engine.getCourts();
            for (const auto& c : courts) {
                std::cout << "代碼: [" << c->getId() << "] | 名稱: " << std::left << std::setw(24) << c->getName()
                          << " | 狀態: " << (c->isUnderMaintenance() ? "🔧  [保養維護中 - 暫停開放]" : "🟢  [營運中 - 開放租借]") << "\n";
            }
            printDivider();

            int courtId = getIntInput("請選擇要調整狀態的場地代碼 (1-4): ");
            auto court = engine.getCourtById(courtId);
            if (!court) {
                std::cout << "⚠️  無效的場地代碼！\n";
                continue;
            }

            int action = getIntInput("請設定狀態 (1 代表 開始保養維修, 0 代表 結束保養開放營運): ");
            if (action == 1) {
                engine.toggleCourtMaintenance(courtId, true);
                std::cout << "🔧  場地 「" << court->getName() << "」 已設定為保養中！\n";
            } else if (action == 0) {
                engine.toggleCourtMaintenance(courtId, false);
                std::cout << "🟢  場地 「" << court->getName() << "」 已恢復正常開放！\n";
            } else {
                std::cout << "⚠️  設定失敗：無效的狀態指令！\n";
            }

        } else if (choice == 4) {
            engine.seedSampleData();
            std::cout << "💡  模擬演示數據匯入成功！您可以到歷史紀錄與營收統計中查看效果。\n";

        } else if (choice == 5) {
            std::string confirm = getStringInput("確定要清空系統所有檔案數據嗎？這會清除所有預約及註冊用戶！(Y/N): ");
            if (confirm == "Y" || confirm == "y") {
                engine.resetSystem();
                std::cout << "🧹  系統已完成初始化，所有資料已清空。\n";
            } else {
                std::cout << "ℹ️  操作取消。\n";
            }

        } else if (choice == 6) {
            std::cout << "👋  管理員登出成功。\n";
            break;
        } else {
            std::cout << "⚠️  選項錯誤，請輸入 1 至 6。\n";
        }
    }
}



// --- Main Program Entry ---

int main() {
    // Fix system outputs for Chinese character encodings in Windows console
    #ifdef _WIN32
    std::system("chcp 65001 > nul");
    #endif

    SystemEngine engine;

    while (true) {
        printHeader("羽球趣 RENT - 羽球場地預約系統");
        std::cout << "1. 登入系統 (Login)\n";
        std::cout << "2. 註冊新會員帳戶 (Register)\n";
        std::cout << "3. 離開系統 (Exit)\n";
        printDivider();

        int mainChoice = getIntInput("請選擇操作功能 (1-3): ");

        if (mainChoice == 1) {
            std::string username = getStringInput("帳號 (Username): ");
            std::string password = getStringInput("密碼 (Password): ");

            auto user = engine.login(username, password);
            if (user) {
                std::cout << "\n✅ 登入成功！";
                if (user->getRole() == "admin") {
                    handleAdminMenu(engine);
                } else {
                    handleCustomerMenu(engine, user);
                }
            } else {
                std::cout << "❌ 登入失敗：帳號或密碼輸入錯誤，或帳戶不存在。\n";
            }

        } else if (mainChoice == 2) {
            std::string username = getStringInput("請輸入欲註冊的新帳號: ");
            if (username.empty()) {
                std::cout << "⚠️  帳號不能為空！\n";
                continue;
            }
            
            if (engine.userExists(username)) {
                std::cout << "⚠️  註冊失敗：該帳號已被註冊使用！\n";
                continue;
            }

            std::string password = getStringInput("請設定密碼: ");
            if (password.empty()) {
                std::cout << "⚠️  密碼不能為空！\n";
                continue;
            }

            if (engine.registerCustomer(username, password)) {
                std::cout << "🎉 註冊成功！請使用新帳密進行登入。\n";
            } else {
                std::cout << "❌ 註冊發生未知錯誤。\n";
            }

        } else if (mainChoice == 3) {
            std::cout << "\n🏸 感謝您使用羽球趣租借系統，祝您打球愉快！再見！\n";
            break;
        } else {
            std::cout << "⚠️ 請選擇正確的操作代碼 (1-3)！\n";
        }
    }

    return 0;
}
