@echo off
chcp 65001 > nul
echo ==============================================
echo   羽球場租借系統 - 開始編譯 C++ 期末專題專案
echo ==============================================
echo.

echo [步驟 1] 檢查編譯器環境...
where g++ >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo 🟢 偵測到 g++ 編譯器，開始編譯...
    g++ -std=c++17 -O2 -Wall main.cpp SystemEngine.cpp -o badminton_reservation.exe
    goto check_result
)

echo ⚠️ 找不到 g++ 編譯器。嘗試偵測 Microsoft Visual Studio MSVC 編譯器...

:: 尋找 Visual Studio vcvars64.bat
set "VCVARS_PATH="
if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS_PATH=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS_PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS_PATH=%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS_PATH=%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS_PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat"
)

if not "%VCVARS_PATH%"=="" (
    echo 🟢 偵測到 Visual Studio MSVC 編譯器，載入環境並編譯...
    call "%VCVARS_PATH%" >nul
    cl.exe /EHsc /std:c++17 /O2 /utf-8 main.cpp SystemEngine.cpp /Fe:badminton_reservation.exe
    goto check_result
)

echo ❌ 錯誤：找不到任何可用的 C++ 編譯器 (g++ 或 MSVC)！
echo 請確認您已安裝 MinGW (g++) 或 Visual Studio (C++ 工作負載)。
echo.
pause
exit /b 1

:check_result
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
