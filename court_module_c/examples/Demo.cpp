#include "CaseSearch.h"
#include "AdvancedSearch.h"
#include "CauseTrie.h"
#include "CsvLoader.h"
#include "DemoSupport.h"
#include <chrono>
#include <iomanip>
#include <sstream>

namespace {

bool readLine(const std::string& prompt, std::string& value) {
    std::cout << prompt << std::flush;
    if (!std::getline(std::cin, value)) {
        return false;
    }
    if (!value.empty() && value.back() == '\r') {
        value.pop_back();
    }
    return true;
}

bool readNumber(const std::string& value, int& number) {
    std::istringstream input(value);
    char extra;
    return (input >> number) && !(input >> extra);
}

const CaseDocument* documentById(const std::vector<CaseDocument>& documents, int id) {
    if (id >= 0 && static_cast<std::size_t>(id) < documents.size() &&
        documents[static_cast<std::size_t>(id)].docId == id) {
        return &documents[static_cast<std::size_t>(id)];
    }
    for (const auto& document : documents) {
        if (document.docId == id) {
            return &document;
        }
    }
    return nullptr;
}

bool showResults(const std::vector<CaseDocument>& documents, const std::vector<int>& ids) {
    std::cout << "\n命中 " << ids.size() << " 份文书。\n";
    if (ids.empty()) {
        return true;
    }
    constexpr std::size_t pageSize = 10;
    std::size_t page = 0;
    const std::size_t pageCount = (ids.size() + pageSize - 1) / pageSize;
    while (true) {
        std::cout << "第 " << page + 1 << '/' << pageCount << " 页\n";
        const std::size_t last = std::min((page + 1) * pageSize, ids.size());
        for (std::size_t i = page * pageSize; i < last; ++i) {
            const CaseDocument* document = documentById(documents, ids[i]);
            if (document != nullptr) {
                std::cout << "[" << document->docId << "] " << document->caseNo
                          << " | " << document->cause << " | " << document->documentType << '\n';
            }
        }
        std::string command;
        if (!readLine("输入 docId 查看全文，n 下一页，p 上一页，b 返回：", command)) {
            return false;
        }
        if (command == "b" || command == "B") {
            return true;
        }
        if (command == "n" || command == "N") {
            if (page + 1 < pageCount) {
                ++page;
            } else {
                std::cout << "已经是最后一页。\n";
            }
            continue;
        }
        if (command == "p" || command == "P") {
            if (page > 0) {
                --page;
            } else {
                std::cout << "已经是第一页。\n";
            }
            continue;
        }
        int id = -1;
        bool inResults = false;
        if (readNumber(command, id)) {
            for (int resultId : ids) {
                if (resultId == id) {
                    inResults = true;
                    break;
                }
            }
        }
        if (!inResults) {
            std::cout << "请输入本次结果中的 docId，或 n / p / b。\n";
            continue;
        }
        const CaseDocument* document = documentById(documents, id);
        if (document == nullptr) {
            std::cout << "未找到该文书。\n";
            continue;
        }
        std::cout << "\n--- 文书详情 ---\n编号：" << document->docId
                  << "\n案号：" << document->caseNo
                  << "\n标题：" << document->title
                  << "\n法院：" << document->court
                  << "\n案由：" << document->cause
                  << "\n日期：" << document->judgeDate
                  << "\n正文：\n" << document->content << "\n--- 详情结束 ---\n";
        if (!readLine("按回车返回原结果页。", command)) {
            return false;
        }
    }
}

bool runMenu(const std::vector<CaseDocument>& documents,
             const CauseTrie& causeTrie) {
    std::cout << "\n1. Trie 案由前缀补全并查询\n"
              << "2. 按完整案由查询\n"
              << "3. 正文单关键词查询（KMP）\n"
              << "4. 正文双关键词查询（KMP AND）\n"
              << "5. AC 自动机多关键词查询（全部命中）\n"
              << "6. 对比 AC 与逐词 KMP（结果、耗时、扫描量）\n"
              << "0. 退出\n";
    std::string choice;
    if (!readLine("请选择：", choice) || choice == "0") {
        return false;
    }
    std::string first;
    std::string second;
    std::vector<int> ids;
    if (choice == "1") {
        if (!readLine("请输入案由前缀：", first)) {
            return false;
        }
        const auto candidates = causeTrie.complete(first);
        if (candidates.empty()) {
            std::cout << "没有匹配的案由。\n";
            return true;
        }
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            std::cout << i + 1 << ". " << candidates[i] << '\n';
        }
        while (true) {
            if (!readLine("请选择案由序号（0 返回）：", second)) {
                return false;
            }
            int selected = -1;
            if (readNumber(second, selected) && selected == 0) {
                return true;
            }
            if (readNumber(second, selected) && selected > 0 &&
                static_cast<std::size_t>(selected) <= candidates.size()) {
                ids = findByCause(documents, candidates[static_cast<std::size_t>(selected - 1)]);
                break;
            }
            std::cout << "案由序号无效，请重新选择。\n";
        }
    } else if (choice == "2") {
        if (!readLine("请输入完整案由：", first)) {
            return false;
        }
        ids = findByCause(documents, first);
    } else if (choice == "3") {
        if (!readLine("请输入关键词：", first)) {
            return false;
        }
        ids = findByKeyword(documents, first);
    } else if (choice == "4") {
        if (!readLine("请输入第一个关键词：", first) ||
            !readLine("请输入第二个关键词：", second)) {
            return false;
        }
        ids = findByTwoKeywords(documents, first, second);
    } else if (choice == "5" || choice == "6") {
        std::string countText;
        if (!readLine("请输入关键词数量（至少 1）：", countText)) return false;
        int count = 0;
        if (!readNumber(countText, count) || count < 1 || count > 100) {
            std::cout << "关键词数量须为 1 到 100。\n";
            return true;
        }
        std::vector<std::string> keywords;
        for (int i = 0; i < count; ++i) {
            std::string keyword;
            if (!readLine("关键词 " + std::to_string(i + 1) + "：", keyword)) return false;
            keywords.push_back(keyword);
        }
        const auto ac = findAllKeywordsAC(documents, keywords);
        ids = ac.docIds;
        if (choice == "6") {
            const auto kmp = findAllKeywordsKmp(documents, keywords);
            std::cout << "\n=== AC 与逐词 KMP 对照 ===\n"
                      << "结果一致：" << (ac.docIds == kmp.docIds ? "是" : "否") << '\n'
                      << "AC 建表：" << ac.buildMilliseconds << " ms；扫描："
                      << ac.scanMilliseconds << " ms；扫描字节：" << ac.bytesScanned
                      << "；状态转移：" << ac.comparisonsOrTransitions << '\n'
                      << "逐词 KMP 建表：" << kmp.buildMilliseconds << " ms；扫描："
                      << kmp.scanMilliseconds << " ms；扫描字节：" << kmp.bytesScanned
                      << "；字符比较：" << kmp.comparisonsOrTransitions << '\n'
                      << "AC 扫描文书数：" << ac.documentsScanned
                      << "；KMP 扫描文书数：" << kmp.documentsScanned << '\n';
            if (ac.docIds != kmp.docIds)
                std::cout << "警告：两种算法结果不一致，请检查实现。\n";
        }
    } else {
        std::cout << "请输入 0 到 6 的菜单编号。\n";
        return true;
    }
    return showResults(documents, ids);
}

}  // namespace

int main(int argc, char* argv[]) {
    c_demo::configureConsole();
    if (argc == 2 && std::string(argv[1]) == "--help") {
        c_demo::printUsage(argv[0]);
        return 0;
    }
    try {
        const auto paths = c_demo::inputPaths(argc, argv);
        const auto start = std::chrono::steady_clock::now();
        const auto documents = loadDocuments(paths);
        const auto causes = collectCauses(documents);
        const CauseTrie causeTrie(causes);
        const double seconds = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - start).count();
        std::cout << "C1 / C2 检索演示\n已加载 " << paths.size() << " 个 CSV、"
                  << documents.size() << " 份文书、" << causes.size() << " 种非空案由。\n"
                  << "加载及词表构建用时 " << std::fixed << std::setprecision(3)
                  << seconds << " 秒。\n";
        bool running = true;
        while (running) {
            try {
                running = runMenu(documents, causeTrie);
            } catch (const std::invalid_argument& error) {
                std::cout << error.what() << '\n';
            }
        }
        std::cout << "已退出。\n";
    } catch (const std::exception& error) {
        std::cerr << "运行失败：" << error.what() << '\n';
        c_demo::printUsage(argv[0]);
        return 1;
    }
    return 0;
}
