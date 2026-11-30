#include "CaseSearch.h"
#include "CsvLoader.h"
#include "../examples/DemoSupport.h"
#include <chrono>
#include <iomanip>
#include <map>
#include <utility>

namespace {

using Clock = std::chrono::steady_clock;

double elapsedMs(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// 标准库匹配仅在验收程序里作为参考答案，正式检索使用 CaseSearch.cpp。
std::vector<int> referenceSearch(const std::vector<CaseDocument>& documents,
                               const std::string& first,
                               const std::string& second = "") {
    std::vector<int> ids;
    for (const auto& document : documents) {
        if (document.content.find(first) != std::string::npos &&
            (second.empty() || document.content.find(second) != std::string::npos)) {
            ids.push_back(document.docId);
        }
    }
    return ids;
}

std::vector<int> naiveReferenceSearch(const std::vector<CaseDocument>& documents,
                                    const std::string& first,
                                    const std::string& second = "") {
    std::vector<int> ids;
    for (const auto& document : documents) {
        if (containsNaive(document.content, first) &&
            (second.empty() || second == first || containsNaive(document.content, second))) {
            ids.push_back(document.docId);
        }
    }
    return ids;
}

void compareRepetitiveText() {
    // 单段重复文本展示两种算法的差异，两次调用都包含各自必要的预处理。
    const std::string text(200000, 'a');
    const std::string pattern = std::string(511, 'a') + 'b';
    auto start = Clock::now();
    const bool naive = containsNaive(text, pattern);
    const double naiveMs = elapsedMs(start);
    start = Clock::now();
    const bool kmp = containsKmp(text, pattern);
    const double kmpMs = elapsedMs(start);
    require(!naive && !kmp && text.find(pattern) == std::string::npos,
            "重复文本上的 KMP / 朴素结果不同");
    std::cout << "REPETITIVE_TEXT_BYTES\t" << text.size()
              << "\nREPETITIVE_PATTERN_BYTES\t" << pattern.size()
              << "\nREPETITIVE_NAIVE_MS\t" << naiveMs
              << "\nREPETITIVE_KMP_MS\t" << kmpMs
              << "\nREPETITIVE_CHECK\tPASS\n";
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
        auto start = Clock::now();
        const auto documents = loadDocuments(paths);
        const double loadMs = elapsedMs(start);
        std::size_t bodyBytes = 0;
        for (const auto& document : documents) {
            bodyBytes += document.content.size();
        }
        std::cout << std::fixed << std::setprecision(3)
                  << "CSV_FILES\t" << paths.size() << '\n'
                  << "DOCUMENTS\t" << documents.size() << '\n'
                  << "BODY_BYTES\t" << bodyBytes << '\n'
                  << "LOAD_MS\t" << loadMs << '\n';

        start = Clock::now();
        const auto causes = collectCauses(documents);
        std::cout << "UNIQUE_CAUSES\t" << causes.size()
                  << "\nCOLLECT_CAUSES_MS\t" << elapsedMs(start) << '\n';

        std::map<std::string, std::vector<int>> expectedCauses;
        for (const auto& document : documents) {
            if (!document.cause.empty()) {
                expectedCauses[document.cause].push_back(document.docId);
            }
        }
        // 词表可能过滤纯空白字段，所以逐项检查正式词表及所有非空白候选。
        for (const auto& cause : causes) {
            require(findByCause(documents, cause) == expectedCauses.at(cause),
                    "完整案由查询结果与参考分组不同");
        }
        std::size_t nonblankCauseCount = 0;
        for (const auto& entry : expectedCauses) {
            try {
                findByCause({}, entry.first);
                ++nonblankCauseCount;
            } catch (const std::invalid_argument&) {
                continue;
            }
        }
        require(causes.size() == nonblankCauseCount, "案由词表有遗漏或重复");
        std::cout << "EXACT_CAUSE_CHECKS\t" << causes.size() << "\tPASS\n";

        const std::vector<std::string> prefixes{"劳动", "民间", "机动车", "不存在的案由前缀"};
        for (const auto& prefix : prefixes) {
            std::vector<std::string> expected;
            for (const auto& cause : causes) {
                if (cause.rfind(prefix, 0) == 0) {
                    expected.push_back(cause);
                }
            }
            const auto actual = completeCauses(causes, prefix);
            require(actual == expected, "案由前缀结果不同");
            std::cout << "PREFIX\t" << prefix << '\t' << actual.size() << "\tPASS\n";
        }

        const std::vector<std::string> keywords{
            "工资", "加班", "解除合同", "借款", "利息", "交通事故", "不存在的检索词_20261125"
        };
        for (const auto& keyword : keywords) {
            start = Clock::now();
            const auto actual = findByKeyword(documents, keyword);
            const double searchMs = elapsedMs(start);
            require(actual == referenceSearch(documents, keyword) &&
                    actual == naiveReferenceSearch(documents, keyword),
                    "单关键词 KMP / 朴素 / 标准库结果不同");
            std::cout << "SINGLE_KMP\t" << keyword << '\t' << actual.size()
                      << '\t' << searchMs << "\tPASS\n";
        }
        const std::vector<std::pair<std::string, std::string>> pairs{
            {"工资", "加班"}, {"借款", "利息"}, {"工资", "工资"}, {"合同", "违约"}
        };
        for (const auto& pair : pairs) {
            start = Clock::now();
            const auto actual = findByTwoKeywords(documents, pair.first, pair.second);
            const double searchMs = elapsedMs(start);
            require(actual == referenceSearch(documents, pair.first, pair.second) &&
                    actual == naiveReferenceSearch(documents, pair.first, pair.second),
                    "双关键词 KMP / 朴素 / 标准库结果不同");
            std::cout << "DOUBLE_KMP\t" << pair.first << " AND " << pair.second
                      << '\t' << actual.size() << '\t' << searchMs << "\tPASS\n";
        }
        compareRepetitiveText();
        std::cout << "ALL_CHECKS_PASSED\n";
    } catch (const std::exception& error) {
        std::cerr << "验收失败：" << error.what() << '\n';
        return 1;
    }
    return 0;
}
