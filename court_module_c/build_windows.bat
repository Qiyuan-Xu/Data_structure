@echo off
setlocal EnableExtensions
chcp 65001 >nul
pushd "%~dp0"
if errorlevel 1 exit /b 1

set "C_ACTION=%~1"
if "%C_ACTION%"=="" set "C_ACTION=build"
if /i "%C_ACTION%"=="build" goto compiler
if /i "%C_ACTION%"=="check" goto compiler
if /i "%C_ACTION%"=="test" goto compiler
if /i "%C_ACTION%"=="sample" goto compiler
if /i "%C_ACTION%"=="data" goto compiler
if /i "%C_ACTION%"=="validate" goto compiler
echo 用法: build_windows.bat [build^|check^|test^|sample^|data^|validate]
set "C_EXIT=2"
goto finish

:compiler
where g++.exe >nul 2>nul
if not errorlevel 1 goto compiler_ready
if exist "C:\msys64\ucrt64\bin\g++.exe" (
    set "PATH=C:\msys64\ucrt64\bin;%PATH%"
    goto compiler_ready
)
echo 未找到 g++ 编译器。请按 README.md 的 Windows 说明安装 MSYS2 UCRT64。
echo 若已安装到其他目录，请将该目录的 bin 加入 PATH 后重新打开 VS Code。
set "C_EXIT=2"
goto finish

:compiler_ready
if /i "%C_ACTION%"=="test" goto run_tests
if /i "%C_ACTION%"=="sample" goto run_sample
if /i "%C_ACTION%"=="data" goto run_data
if /i "%C_ACTION%"=="validate" goto run_validate
if not exist "build" (
    mkdir "build"
    if errorlevel 1 goto failed
)

echo [1/4] 编译 C 模块演示程序...
g++.exe -std=c++17 -O2 -Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 -I. -I..\court_module_a CaseSearch.cpp KmpMatcher.cpp CauseTrie.cpp AhoCorasick.cpp AdvancedSearch.cpp ..\court_module_a\CsvLoader.cpp examples\Demo.cpp -o build\module_c_demo.exe
if errorlevel 1 goto failed

echo [2/4] 编译 C 模块验收程序...
g++.exe -std=c++17 -O2 -Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 -I. -I..\court_module_a CaseSearch.cpp KmpMatcher.cpp CauseTrie.cpp AhoCorasick.cpp AdvancedSearch.cpp ..\court_module_a\CsvLoader.cpp tests\TestModuleC.cpp -o build\module_c_tests.exe
if errorlevel 1 goto failed

echo [3/4] 编译真实数据核验程序...
g++.exe -std=c++17 -O2 -Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 -I. -I..\court_module_a CaseSearch.cpp KmpMatcher.cpp CauseTrie.cpp AhoCorasick.cpp AdvancedSearch.cpp ..\court_module_a\CsvLoader.cpp tests\ValidateRealData.cpp -o build\module_c_validate.exe
if errorlevel 1 goto failed

echo [4/4] 编译进阶算法验收程序...
g++.exe -std=c++17 -O2 -Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 -I. -I..\court_module_a CaseSearch.cpp KmpMatcher.cpp CauseTrie.cpp AhoCorasick.cpp AdvancedSearch.cpp ..\court_module_a\CsvLoader.cpp tests\TestAdvanced.cpp -o build\module_c_advanced_tests.exe
if errorlevel 1 goto failed

echo C 模块四个程序编译完成。
if /i "%C_ACTION%"=="check" goto run_tests
if /i "%C_ACTION%"=="test" goto run_tests
set "C_EXIT=0"
goto finish

:run_tests
if not exist "build\module_c_tests.exe" goto missing_binary
build\module_c_tests.exe "..\court_module_a\examples\sample.csv"
if errorlevel 1 goto failed
build\module_c_advanced_tests.exe
set "C_EXIT=%ERRORLEVEL%"
goto finish

:run_sample
if not exist "build\module_c_demo.exe" goto missing_binary
build\module_c_demo.exe "..\court_module_a\examples\sample.csv"
set "C_EXIT=%ERRORLEVEL%"
goto finish

:run_data
if not exist "build\module_c_demo.exe" goto missing_binary
build\module_c_demo.exe --data-dir data
set "C_EXIT=%ERRORLEVEL%"
goto finish

:run_validate
if not exist "build\module_c_validate.exe" goto missing_binary
build\module_c_validate.exe --data-dir data
set "C_EXIT=%ERRORLEVEL%"
goto finish

:missing_binary
echo 未找到可执行文件，请先运行 build_windows.bat build。
set "C_EXIT=2"
goto finish

:failed
echo 编译失败，请查看上面的第一条错误。
set "C_EXIT=1"

:finish
popd
exit /b %C_EXIT%
