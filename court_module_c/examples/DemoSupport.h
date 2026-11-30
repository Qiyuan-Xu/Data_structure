#ifndef COURT_C_DEMO_SUPPORT_H
#define COURT_C_DEMO_SUPPORT_H

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace c_demo {

inline void configureConsole() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
}

inline void printUsage(const char* program) {
    std::cout << "用法：\n  " << program << "\n  " << program
              << " 文件1.csv [文件2.csv ...]\n  " << program
              << " --data-dir 数据文件夹\n"
              << "不带参数时读取 A 的四条联调样例。--data-dir 递归收集 CSV，按路径排序。\n";
}

inline std::vector<std::string> inputPaths(int argc, char* argv[]) {
    namespace fs = std::filesystem;
    if (argc == 1) {
        const std::vector<fs::path> candidates{
            "../court_module_a/examples/sample.csv",
            "court_module_a/examples/sample.csv",
            fs::path(argv[0]).parent_path() / "../../court_module_a/examples/sample.csv",
            fs::path(argv[0]).parent_path() / "../../../court_module_a/examples/sample.csv"
        };
        for (const fs::path& candidate : candidates) {
            if (fs::is_regular_file(candidate)) {
                return {candidate.lexically_normal().string()};
            }
        }
        throw std::runtime_error("找不到 A 的 sample.csv，请显式传入 CSV 路径。");
    }
    std::vector<std::string> paths;
    if (std::string(argv[1]) == "--data-dir") {
        if (argc != 3) {
            throw std::invalid_argument("--data-dir 后面需要且只能有一个文件夹路径。");
        }
        const fs::path directory(argv[2]);
        if (!fs::is_directory(directory)) {
            throw std::invalid_argument("数据文件夹不存在：" + directory.string());
        }
        for (const auto& entry : fs::recursive_directory_iterator(directory)) {
            const auto extension = entry.path().extension().string();
            if (entry.is_regular_file() && (extension == ".csv" || extension == ".CSV")) {
                paths.push_back(entry.path().lexically_normal().string());
            }
        }
        std::sort(paths.begin(), paths.end());
        if (paths.empty()) {
            throw std::invalid_argument("数据文件夹内没有 CSV 文件。");
        }
    } else {
        for (int i = 1; i < argc; ++i) {
            const std::string argument(argv[i]);
            if (argument.rfind("--", 0) == 0) {
                throw std::invalid_argument("不认识的参数：" + argument);
            }
            paths.push_back(argument);
        }
    }
    // 同一个文件重复传入会产生重复文书，因此演示入口直接提示修正。
    for (std::size_t i = 0; i < paths.size(); ++i) {
        if (!fs::is_regular_file(paths[i])) {
            throw std::invalid_argument("CSV 文件不存在：" + paths[i]);
        }
        for (std::size_t j = 0; j < i; ++j) {
            if (fs::equivalent(paths[i], paths[j])) {
                throw std::invalid_argument("重复传入同一 CSV：" + paths[i]);
            }
        }
    }
    return paths;
}

}  // namespace c_demo

#endif
