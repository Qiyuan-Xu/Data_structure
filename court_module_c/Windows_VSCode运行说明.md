# Windows + VS Code：运行 C1 / C2（手写 KMP）

C1 使用 `vector` 顺序检查案由前缀，C2 的单词与双词正文检索使用手写 KMP。朴素匹配保留作为验证对照；运行菜单和命令不变。

## 1. 解压并打开正确文件夹

先解压代码包，建议放在英文路径，例如 `D:\DataStructure`。里面应能看到并列的 `court_module_a`、`court_module_c`、`court_module_d`。

在 VS Code 中选择“文件 → 打开文件夹”，打开 `court_module_c`。也可以打开这个文件夹里的 `C_Module.code-workspace`。保留上一级的 A 目录，否则会缺少公共头文件和 CSV 加载函数。

打开“终端 → 新建终端”。以下操作默认终端当前目录是 `court_module_c`，PowerShell 或命令提示符都可以。

## 2. 先检查编译器

输入：

```powershell
g++ --version
```

如果显示版本，先进行下一节的编译测试。如果提示找不到命令，可以先尝试 `.\build_windows.bat check`：脚本还能识别默认路径 `C:\msys64\ucrt64\bin\g++.exe`。

确实没有编译器时，按下面步骤配置：

1. 在 VS Code 扩展中安装 Microsoft 的 **C/C++**。
2. 从 [MSYS2 官方网站](https://www.msys2.org/) 安装 MSYS2，推荐保留默认目录。
3. 打开 MSYS2 终端，执行下面的安装命令，按提示选择默认组件并确认安装。

```bash
pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain
```

4. 将 `C:\msys64\ucrt64\bin` 加入 Windows 用户 `Path`，然后重新打开 VS Code 和终端。
5. 再执行 `g++ --version`。

这些步骤依据 [VS Code 官方 GCC / MinGW 配置指南](https://code.visualstudio.com/docs/cpp/config-mingw)。若 MSYS2 安装在其他位置，以实际安装目录为准。VS Code 和 C/C++ 扩展本身不提供编译器。

脚本只在当前进程中补充默认编译器路径，不会替你修改系统环境变量。

## 3. 编译并验收

```powershell
.\build_windows.bat check
```

正常情况下依次出现三条编译提示，然后显示：

```text
[通过] A/C 四条 CSV 联调样例。
[通过] C1 前缀、精确匹配、空值、组合案由和编号规则。
[通过] C2 双词 AND、重复词、UTF-8、全量检索及朴素参考。
[通过] KMP 前缀表、多次回退、中文重叠、模式复用和空模式规则。
[通过] 空字符串、ASCII 空白和全角空格输入拒绝。
[通过] 800 组固定种子随机字符串：KMP、朴素算法与标准库对照。
C1 / C2 全部通过，共 1708 项检查。
```

`build` 文件夹中会生成 `module_c_demo.exe`、`module_c_tests.exe` 和 `module_c_validate.exe`。只想编译时运行 `.\build_windows.bat build`；只想重新执行已有测试时运行 `.\build_windows.bat test`。

## 4. 打开样例菜单

```powershell
.\build_windows.bat sample
```

菜单如下：

```text
1. 输入案由前缀并选择案由
2. 按完整案由查询
3. 正文单关键词查询
4. 正文双关键词查询（同时包含）
0. 退出
```

建议第一次按以下顺序演示：

1. 选择 `1`，输入 `劳动`，再输入 `1` 选择 `劳动争议`；应显示 4 份文书。
2. 输入 `b` 返回主菜单，选择 `3`，输入 `工资`；应显示编号 0、2、3。
3. 输入 `b`，选择 `4`，依次输入 `工资`、`加班`；应只显示编号 0。
4. 在结果页输入 `0` 查看文书 0 的全文，按回车回到结果页，再输入 `b`。
5. 在主菜单输入 `0` 退出。

注意：结果页的 `0` 是文书编号；结果页返回用 `b`，主菜单退出才用 `0`。

## 5. 放入全部真实数据

先解压你已有的“司法智能-2024天津裁判文书.zip”。然后把 12 个月的 CSV **复制**到 `court_module_c\data`，将副本按月份命名为 `01.csv` 至 `12.csv`。只改文件名，不修改 CSV 内容，也不需要用 Excel 另存。

也可以在 VS Code 的 PowerShell 终端中运行下面的复制命令。先把第一行改成解压后的原始数据文件夹路径；目标 `data` 应尚不存在，避免覆盖已有数据。

```powershell
$cSourceDir = 'D:\原始数据所在文件夹'
$cCsvFiles = @(Get-ChildItem -LiteralPath $cSourceDir -Filter *.csv -Recurse -File | Sort-Object FullName)
if ($cCsvFiles.Count -ne 12) { throw '请确认源文件夹中恰好有 12 个按月份区分的 CSV。' }
if (Test-Path -LiteralPath '.\data') { throw 'data 已存在，请先核对其中内容，避免重复复制。' }
New-Item -ItemType Directory -Path '.\data' | Out-Null
for ($cIndex = 0; $cIndex -lt $cCsvFiles.Count; $cIndex++) {
    $cDestination = '.\data\{0:D2}.csv' -f ($cIndex + 1)
    Copy-Item -LiteralPath $cCsvFiles[$cIndex].FullName -Destination $cDestination
}
```

这段按原路径排序后编号，适用于原始月份文件名。查看排序结果即可确认月份顺序：

```powershell
$cCsvFiles | Select-Object Name
```

A 使用窄字符串文件路径。为减少 Windows 系统代码页差异，推荐项目路径和 CSV 副本路径均使用英文及数字，例如 `D:\DataStructure\court_module_c\data\01.csv`。控制台 UTF-8 设置解决输入输出编码，不保证任意中文文件路径都兼容。

完成编译后打开全量菜单：

```powershell
.\build_windows.bat data
```

运行全量数据核验：

```powershell
.\build_windows.bat validate
```

数据正确时应读取 40,900 份文书、435 种非空案由；单词“工资”命中 2,019 份，双词“工资”和“加班”同时命中 255 份。完整实测结果见 [测试报告](测试报告.md)。

每个月只放一份 CSV，不要把样例 CSV、Excel 临时文件或重复备份混入 `data`。

## 6. 使用 VS Code 任务

打开 C 文件夹后，可以按 `Ctrl+Shift+B` 执行默认的 `C: Build`。也可以在“终端 → 运行任务”中选择：

- `C: Build`：编译三个程序。
- `C: Test`：编译后自动执行测试。
- `C: Run sample`：编译后运行四条样例菜单。

项目由多个 `.cpp` 组成，C 的正式实现需要同时编译 `CaseSearch.cpp` 和 `KmpMatcher.cpp`，并链接 A 的 `CsvLoader.cpp`。提供的任务和批处理已包含这些文件；不要仅运行当前打开的一个 `.cpp`。当前任务配置针对打开 `court_module_c` 的情况；打开整个仓库时，可以先在终端进入这个文件夹再运行批处理。

## 7. 常见问题

| 现象 | 处理方式 |
| --- | --- |
| `g++` 不是内部或外部命令 / 无法识别 | 安装工具链；确认 `Path` 指向 `ucrt64\bin`，重新打开终端 |
| `CaseDocument.h: No such file or directory` | 确保 A、C 目录并列，并通过提供的脚本编译 |
| `undefined reference to loadDocuments` | 编译时缺少 A 的 `CsvLoader.cpp`；使用整模块编译命令 |
| `undefined reference to KmpMatcher::...` | 编译或链接时漏掉了 `KmpMatcher.cpp`；使用更新后的批处理或 VS Code 任务 |
| `undefined reference to main` | 单独编译了核心实现；改用批处理或 VS Code 任务 |
| `multiple definition of main` | 把演示与两个测试入口一起编译了；它们应生成不同可执行程序 |
| 找不到 `libstdc++-6.dll` 等 | 使用批处理启动；或把编译器 `bin` 加入用户 `Path`，重新打开终端 |
| 中文输入或显示乱码 | 文件保存为 UTF-8；使用 VS Code 集成终端。脚本和演示程序已设置 UTF-8 控制台 |
| 打不开 CSV | 核对当前目录、目录并列关系和文件是否解压；优先使用英文项目路径与 `01.csv` 等副本名 |
| `filesystem` 编译或链接错误 | 使用当前 MSYS2 UCRT64 g++，旧版 MinGW 可能缺少完整 C++17 文件系统支持 |
| VS Code 红线但编译通过 | 使用 `C/C++: Select IntelliSense Configuration` 选择实际 g++；重新打开 C 文件夹 |

Windows 控制台编码设置参见 [Microsoft Console Code Pages](https://learn.microsoft.com/en-us/windows/console/console-code-pages)。

## 8. 这次交付的验证边界

本次已在 Linux/g++ 上编译并通过 C 的 1708 项检查，其中 800 组固定随机样例同时核对 KMP、朴素算法和标准库参考结果。全部 40,900 份文书的核对结果、A/D 原有测试和交互菜单的实际验证范围见 [测试报告](测试报告.md)。Windows 批处理、VS Code 配置、UTF-8 参数及 CMake 配置已静态检查，但当前环境没有 Windows，也未运行 CMake 构建，尚未在你的电脑上实际执行。若本地报错，保留终端中的第一条错误和它前面的编译命令即可定位，不必重新整理数据或分工材料。
