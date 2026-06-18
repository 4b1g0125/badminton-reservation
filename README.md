# 羽球趣 RENT - 終端機版羽球場地租借預約系統 (C++ 期末專題)

本專案為 C++ 撰寫的羽球場地租借系統（Badminton Court Reservation System），特別針對學術期末專案要求進行設計，完整呈現物件導向設計（OOP）、類別繼承與多型、檔案讀寫持久化存取、STL 標準函式庫之整合，並提供防呆且完整的終端機互動式介面（Command-Line Interface, CLI）。

---

## 🌟 核心設計規格與評分要求對應

1. **類別繼承與多型功能 (OOP Inheritance & Polymorphism)**
   - **使用者繼承體系**：
     - 基底類別 `User`：定義通用使用者屬性（帳號、密碼、密碼驗證、角色）。
     - 衍生類別 `Customer`（球友會員）：進行場地查詢、建立預約、查詢個人預約與取消預約。
     - 衍生類別 `Admin`（系統管理員）：檢視全館預約、查看營業額統計與場地使用率、將場地切換為保養維護狀態。
   - **球場繼承與多型體系**：
     - 基底類別 `Court`：抽象基底類別，定義球場通用屬性（球場ID、名稱、基本定價、保養狀態）。
     - 衍生類別 `StandardCourt`（標準場地）：平日離峰 NT$300/時，平日尖峰 (17:00-22:00) 1.3 倍計費，週末全天 1.5 倍計費。
     - 衍生類別 `PremiumCourt`（頂級冷氣場地）：平日離峰定價更高，平日尖峰 (17:00-22:00) 1.5 倍計費，週末全天 1.8 倍計費，並加收冷氣設備維護費（Amenity Fee）。
     - **多型呈現**：虛擬函式 `getPrice(int hour, bool isWeekend)` 與 `getType()` 在執行期透過基底指標進行動態綁定（Dynamic Binding），動態計算每小時之最終租借租金。

2. **檔案讀寫與資料持久化 (File I/O Persistence)**
   - 系統採用冒號 `:` 分隔格式，將資料存入純文字檔案，程式啟動時自動載入，異動時即時同步寫入：
     - `users.txt`：存取會員帳號、密碼與權限角色。
     - `courts.txt`：存取場地代碼、類型、名稱、基本定價、保養狀態與額外設備費。
     - `reservations.txt`：存取預約編號、日期、時段、場地ID、租借人、租借金額、預約狀態（Active / Cancelled）與聯絡手機。

3. **STL 標準類別庫應用 (STL Integration)**
   - `std::vector`：動態儲存全部預約紀錄，以及管理以智慧指標 `std::shared_ptr<Court>` 與 `std::shared_ptr<User>` 指向的衍生類別物件，避免手動釋放記憶體造成的 Memory Leak。
   - `std::map`：於後台管理分析時，使用 map 統計各場地的有效預約次數，便於生成營業熱度統計。
   - `<algorithm>`：使用 `std::find_if` 與條件式，高效率檢索使用者帳號、過濾特定球友的預約清單。
   - `<iomanip>`：於終端機輸出預約表格、營收分析時進行寬度對齊（`std::setw`）與排版格式控制。

4. **終端機模擬完整的 UI 操作介面 (Interactive Terminal UI)**
   - **防死鎖與無限迴圈設計**：全面採用 `std::getline` 讀取輸入字串，再經由轉型與防呆機制處理，徹底杜絕使用者在數字選單中輸入英文字母時，所造成的終端機卡死與無限迴圈問題。
   - **即時 ASCII 預約課表 grid**：以表格方式橫向呈現「場地 1 ~ 4」，縱向呈現「08:00 至 22:00」每個整點時段。以色彩代號（🟢 可預約、🔴 已被租借、⚠️ 保養中）即時輸出，直觀好用。

---

## 📐 系統類別圖 (Class Diagram)

```mermaid
classDiagram
    class User {
        #string username
        #string password
        #string role
        +getUsername() string
        +getPassword() string
        +getRole() string
        +verifyPassword(string pwd) bool
    }
    User <|-- Customer
    User <|-- Admin

    class Court {
        #int courtId
        #string courtName
        #double basePrice
        #bool underMaintenance
        +getId() int
        +getName() string
        +getBasePrice() double
        +isUnderMaintenance() bool
        +setUnderMaintenance(bool)
        +getPrice(int hour, bool isWeekend)* double
        +getType()* string
    }
    Court <|-- StandardCourt
    Court <|-- PremiumCourt

    class Reservation {
        +string id
        +string date
        +int hour
        +int courtId
        +string courtName
        +string username
        +double price
        +string status
        +string phone
        +string createdAt
    }

    class SystemEngine {
        -vector~shared_ptr~Court~~ courts
        -vector~shared_ptr~User~~ users
        -vector~Reservation~ bookings
        +initDefaultData()
        +seedSampleData()
        +login(string, string) shared_ptr~User~
        +registerCustomer(string, string) bool
        +isSlotAvailable(string, int, int) bool
        +makeBooking(string, string, int, int, string, double&) bool
        +cancelBooking(string, string, bool, string&) bool
        +getStatistics(double&, int&, int&, vector&)
    }

    SystemEngine o-- User
    SystemEngine o-- Court
    SystemEngine o-- Reservation
```

---

## 🛠️ 開發迭代與流程說明

- **第一階段：規格與架構設計**  
  確定物件導向的多型繼承核心，宣告 `User` 與 `Court` 類別，設計動態定價演算公式（平日、週末、尖峰加成）。
- **第二階段：資料層與文件持久化**  
  設計 `SystemEngine` 的檔案讀寫機制，建置以冒號 `:` 分隔的文字資料庫讀寫功能，實現資料的儲存與重設還原。
- **第三階段：互動控制層開發**  
  完成 `main.cpp` 選單系統，實作球友預約功能與防呆機制，建立 ASCII 時段狀態課表格線渲染。
- **第四階段：管理與統計功能**  
  完成管理員後台，支援場地保養狀態切換、統計數據輸出與迷你水平長條圖繪製。
- **第五階段：編譯、測試與除錯**  
  以 `g++ -std=c++17 -Wall` 進行編譯，修正 C++ 標準程式庫相容性、檔案關閉與記憶體洩漏漏洞。

---

## 🚀 編譯與執行指南

### 適用於 Windows 系統 (快速一鍵編譯)

專案目錄中已為您配置好 `compile.bat` 批次檔，請按以下步驟執行：
1. 確認您的電腦已安裝 `g++` 編譯器環境（如 MinGW）並設定好環境變數。
2. 直接**雙擊執行 `compile.bat`**。
3. 若編譯成功，會自動於同目錄下產生 `badminton_reservation.exe` 執行檔。
4. 於命令提示字元 (cmd) 中輸入 `.\badminton_reservation.exe` 或直接雙擊它即可啟動系統。

### 適用於 macOS / Linux 系統

打開終端機 (Terminal) 切換至本專案目錄下，輸入以下指令進行編譯：
```bash
g++ -std=c++17 -O2 main.cpp SystemEngine.cpp -o badminton_reservation
./badminton_reservation
```

---

## 💡 系統預設測試帳號

為方便期末展示評分，系統在首次執行時會自動生成以下帳號與基礎場地：
- **一般會員帳號**（可自行於介面中註冊，或使用模擬測試帳戶）：
  - 帳號：`customer1` | 密碼：`123456`
  - 帳號：`customer2` | 密碼：`123456`
- **系統管理員帳戶**：
  - 帳號：`admin` | 密碼：`admin`

*提示：登入管理員帳號 (`admin`/`admin`) 後，可點選選單 **「4. 匯入預設模擬演示數據」**，系統會立刻寫入歷史預約，這時您到「營收分析」功能便能看到精美的統計圖表與營收報表！*
