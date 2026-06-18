@echo off
chcp 65001 > nul
echo ==============================================
echo   羽球場租借系統 - 開始編譯 C++ 期末專題專案
echo ==============================================
echo.
echo [步驟 1] 檢查 g++ 編譯器環境...
where g++ >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo ❌ 錯誤：找不到 g++ 編譯器！請確認您已安裝 MinGW 並且已設定 PATH 環境變數。
    echo.
    pause
    exit /b 1
)

echo [步驟 2] 開始編譯程式碼 (main.cpp, SystemEngine.cpp)...
g++ -std=c++17 -O2 -Wall main.cpp SystemEngine.cpp -o badminton_reservation.exe

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ==============================================
    echo  ✨ 編譯成功！已產生執行檔：badminton_reservation.exe
    echo ==============================================
    echo.
    echo [提示] 雙擊 `badminton_reservation.exe` 或在此視窗輸入 `.\badminton_reservation.exe` 即可啟動系統。
) else (
    echo.
    echo ==============================================
    echo  ❌ 編譯失敗！請檢查上方錯誤訊息並修正語法問題。
    echo ==============================================
)
echo.
pause
