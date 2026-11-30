# C 模块：案由与正文检索（C1 / C2，手写 KMP）

本模块直接使用 A 的 `CaseDocument`、`loadDocuments()` 和 `docId`，向 E 提供可调用的检索函数，并附独立菜单和验收程序。采用 C++17：C1 用字符串、`vector` 和顺序查找完成案由补全与查询；C2 用手写 KMP 完成正文检索，保留朴素匹配作为对照。

## 先运行起来

保留 `court_module_a`、`court_module_c`、`court_module_d` 三个文件夹的并列关系。使用 VS Code 打开本文件所在的 **`court_module_c` 文件夹**，然后新建终端。

Windows 下依次运行：

```powershell
.\build_windows.bat check
.\build_windows.bat sample
```

第一条编译并执行小样例与边界测试，预期显示“共 1708 项检查”；第二条打开交互菜单。没有安装 g++ 时，请看 [Windows／VS Code 运行说明](Windows_VSCode运行说明.md)。已有 MSYS2 默认路径下的编译器时，脚本也能自动找到。

Linux / macOS 可以从仓库根目录运行：

```bash
make -C court_module_c check
make -C court_module_c demo
```

## 功能与约定

| 功能 | 输入 | 输出与规则 |
| --- | --- | --- |
| 建立案由词表 | A 的全部文书 | 非空案由去重，保留首次出现顺序 |
| 案由补全 | 前缀，如“劳动” | 顺序检查词表，返回所有以该前缀开头的案由 |
| 案由查询 | 补全后选中的完整案由 | 精确匹配该字段的文书 `docId` 列表 |
| 单关键词正文检索 | 一个非空关键词 | 用 KMP 检索，返回正文含该字面子串的文书编号 |
| 双关键词正文检索 | 两个非空关键词 | 用 KMP 检索，同一正文同时含两个词；顺序和间距不限 |

- 检索全部文书，包含裁定书、刑事文书等。
- `docId` 表示一份文书；同案号的不同文书分别保留。结果沿用输入列表顺序，不改原列表。
- 空字符串、纯 ASCII 空白、纯全角空格输入会抛出 `std::invalid_argument`；菜单捕获异常后提示重新输入。
- 正常输入不自动去除前后空格，不分词，不扩展同义词，不忽略英文大小写。
- 案由沿用 A 的原字段。`劳动争议、人事争议` 是一个完整值，不自行拆成两个案由。
- 中文在统一 UTF-8 编码下按字节精确比较。正文检索使用手写 KMP；朴素算法和标准库 `find` 用于结果对照，标准库 `find` 不参与正式检索实现。
- C1 仍采用 `vector` 顺序补全，没有使用 Trie。C2 的每个不同关键词在一次全量查询中只建立一次 KMP 前缀表，随后复用该表扫描各篇正文；相同的两个关键词按单词查询处理。
- A 生成的 `docId` 在一次加载中唯一。C 返回真实编号，即使测试时编号不连续，也不把数组下标当成编号。

## 交给 E 的接口

在菜单文件中引入 `CaseSearch.h`，将 **`CaseSearch.cpp` 和 `KmpMatcher.cpp` 都加入项目编译源文件**，并把 A、C 两个文件夹都加入头文件搜索路径。A 的 `CsvLoader.cpp` 在整个目标中只编译一次。现有案由、单词和双词查询的参数及返回类型保持不变，E 的调用方式无需调整。

```cpp
#include "CsvLoader.h"
#include "CaseSearch.h"

std::vector<CaseDocument> documents = loadDocuments(csvPaths);
std::vector<std::string> causes = collectCauses(documents);

auto candidates = completeCauses(causes, "劳动");
auto causeIds = findByCause(documents, "劳动争议");
auto singleIds = findByKeyword(documents, "工资");
auto doubleIds = findByTwoKeywords(documents, "工资", "加班");
```

这段是调用示例，`csvPaths` 由 E 的项目入口提供。词表在启动后构建一次即可；文书列表变化后重新构建。C 不需要调用律师抽取函数。

| 函数 | 返回类型 |
| --- | --- |
| `collectCauses(documents)` | `std::vector<std::string>` |
| `completeCauses(causes, prefix)` | `std::vector<std::string>` |
| `findByCause(documents, cause)` | `std::vector<int>` |
| `containsKmp(text, keyword)` | `bool`，单篇正文的 KMP 查询 |
| `containsNaive(text, keyword)` | `bool`，保留的朴素匹配对照接口 |
| `findByKeyword(documents, keyword)` | `std::vector<int>` |
| `findByTwoKeywords(documents, first, second)` | `std::vector<int>` |

完整参数类型见 `CaseSearch.h`。两个字符串参数分别输入两个词，不把“工资 加班”自动拆成两次搜索。

底层 `KmpMatcher` 定义在 `KmpMatcher.h`：构造时手写前缀表，`contains(text)` 复用该表扫描正文，`prefixTable()` 提供只读前缀表用于讲解和测试。这个通用类拒绝空模式串，但允许非空的纯空白模式；上表的业务查询入口另行拒绝空白关键词。

`examples/Demo.cpp`、`tests/TestModuleC.cpp`、`tests/ValidateRealData.cpp` 都有各自的 `main()`，只用于独立演示或验收。E 合并主程序时接入 `CaseSearch.cpp` 和 `KmpMatcher.cpp`，不要把三个 `main()` 同时编入同一个程序。

## 四条统一样例的验收操作

运行 `.\build_windows.bat sample` 后按下表操作。

| 菜单操作 | 预期结果 |
| --- | --- |
| 选择 1，输入“劳动”，选择“劳动争议” | 文书 0、1、2、3，共 4 份 |
| 选择 2，输入“劳动争议” | 文书 0、1、2、3，共 4 份 |
| 选择 3，输入“工资” | 文书 0、2、3，共 3 份 |
| 选择 4，分别输入“工资”“加班” | 文书 0，共 1 份 |
| 选择 3，输入不存在的词 | 提示命中 0 份 |
| 查询时直接回车 | 提示不能为空 |

结果页每页 10 份，输入 `n` / `p` 翻页、`b` 返回；输入本次结果中的 `docId` 可查看全文，回车返回原结果页。主菜单输入 `0` 退出。

## 全量数据

原始数据不重复放入代码包。将用户已有的 12 个月 CSV 复制到本目录下的 `data` 文件夹，建议依次使用 `01.csv` 至 `12.csv` 作为副本文件名。CSV 内容保持不变。具体复制命令见 Windows 说明。

先完成编译，再运行：

```powershell
.\build_windows.bat data
.\build_windows.bat validate
```

`data` 打开全量检索菜单；`validate` 将真实数据的案由查询和正文检索与独立参考结果核对。脚本会为当前进程设置必要的编译器运行库路径。

程序也支持直接传文件或文件夹；此时请确保编译器运行库已能从 PATH 找到。

```powershell
.\build\module_c_demo.exe data\01.csv data\02.csv
.\build\module_c_demo.exe --data-dir data
.\build\module_c_validate.exe --data-dir data
```

文件夹模式会递归读取其中的 CSV，并按完整路径排序。每个月只放一份，不混入四条样例或重复备份；一次传入全部月份即可保持全局编号。

## 文件说明

| 文件 | 用途 |
| --- | --- |
| `CaseSearch.h` / `CaseSearch.cpp` | C1 案由查询、C2 业务查询与输入校验，交给 E 接入 |
| `KmpMatcher.h` / `KmpMatcher.cpp` | 手写 KMP 前缀表和正文扫描，C2 的正式匹配实现 |
| `examples/Demo.cpp` | 独立交互菜单、结果分页、详情查看 |
| `examples/DemoSupport.h` | 演示和验收的输入路径处理、Windows 控制台 UTF-8 设置 |
| `tests/TestModuleC.cpp` | 四条 CSV 联调、KMP 前缀表与回退边界、800 组固定随机样例的双算法对照 |
| `tests/ValidateRealData.cpp` | 全量数据结果核对与查询耗时测量 |
| `build_windows.bat` | Windows 编译、测试、样例及真实数据运行入口 |
| `Makefile` / `CMakeLists.txt` | 其他环境或全组集成可用的构建配置 |
| `.vscode/tasks.json` / `.vscode/settings.json` | VS Code 任务和 UTF-8、头文件路径配置 |
| `C_Module.code-workspace` | 一键以 C 文件夹为 VS Code 工作区打开 |
| `Windows_VSCode运行说明.md` | 环境检查、安装、运行和常见报错处理 |
| `代码讲解.md` | 算法原理、复杂度、核心代码行数、答辩准备 |
| `测试报告.md` | 本次真实测试的结果、环境与验证范围 |
| `verification/` | 小样例及全量数据核对记录、环境信息 |

## CMake（可选）

在仓库根目录运行：

```text
cmake -S court_module_c -B court_module_c/build-cmake
cmake --build court_module_c/build-cmake --config Release
ctest --test-dir court_module_c/build-cmake -C Release --output-on-failure
```

CMake 配置支持 MSVC 的 `/utf-8`，以及 GCC 的 UTF-8 输入与执行字符集。本次在 Linux/g++ 下实际编译和运行；Windows 批处理、VS Code 配置及 CMake 配置做了静态核对，Windows 和 CMake 构建尚未实测。

## 提交给小组

把整个 `court_module_c` 文件夹放到现有仓库中，与 A、D 的目录并列。`build`、`build-cmake`、`data` 是本地生成内容，已在本模块忽略规则中排除。原有 A、D 文件不需要替换。E 只需接入 C 的公共头文件和实现，演示菜单不替代全组最终菜单。

## 进阶算法版本

本模块包含以下三种进阶算法：

- **Trie 字典树**：用于案由前缀补全（`CauseTrie.h/.cpp`）。
- **手写 KMP**：用于单关键词和双关键词正文检索（`KmpMatcher.h/.cpp`）。
- **AC 自动机**：用于多关键词一次扫描正文（`AhoCorasick.h/.cpp`）。多关键词采用 AND 语义，即同一份文书必须包含所有输入关键词。

菜单新增：
- `5`：输入多个关键词，使用 AC 自动机检索同时包含全部关键词的文书。
- `6`：对比 AC 与逐词 KMP 的结果一致性、构建耗时、扫描耗时、扫描字节数和状态转移/字符比较次数。

运行进阶算法测试：

```bash
./build/module_c_advanced_tests
```

Windows 用户运行：

```powershell
.\build_windows.bat check
```

完整算法原理、复杂度、统计口径及集成要求见 `代码讲解.md`。
