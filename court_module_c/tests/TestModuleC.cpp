#include "CaseSearch.h"
#include "CsvLoader.h"
#include "KmpMatcher.h"

#include <exception>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::size_t checksPassed = 0;

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
    ++checksPassed;
}

template <typename Function>
void expectInvalid(Function function, const std::string& message) {
    try {
        function();
    } catch (const std::invalid_argument&) {
        ++checksPassed;
        return;
    }
    throw std::runtime_error(message + "：应抛出 std::invalid_argument");
}

CaseDocument makeDocument(int id, const std::string& caseNo,
                          const std::string& cause, const std::string& content) {
    CaseDocument document;
    document.docId = id;
    document.caseNo = caseNo;
    document.title = "测试文书" + std::to_string(id);
    document.cause = cause;
    document.content = content;
    document.caseType = "民事";
    document.procedure = "一审";
    document.documentType = "判决书";
    return document;
}

bool sameDocuments(const std::vector<CaseDocument>& left,
                   const std::vector<CaseDocument>& right) {
    if (left.size() != right.size()) {
        return false;
    }
    for (std::size_t i = 0; i < left.size(); ++i) {
        const auto& a = left[i];
        const auto& b = right[i];
        if (a.docId != b.docId || a.caseNo != b.caseNo || a.title != b.title ||
            a.court != b.court || a.documentType != b.documentType ||
            a.caseType != b.caseType || a.procedure != b.procedure ||
            a.judgeDate != b.judgeDate || a.cause != b.cause ||
            a.result != b.result || a.features != b.features ||
            a.content != b.content || a.agents.size() != b.agents.size()) {
            return false;
        }
        for (std::size_t j = 0; j < a.agents.size(); ++j) {
            if (a.agents[j].lawyerName != b.agents[j].lawyerName ||
                a.agents[j].firmName != b.agents[j].firmName) {
                return false;
            }
        }
    }
    return true;
}

void testHandoffSample(const std::string& csvPath) {
    const auto documents = loadDocuments({csvPath});
    const auto before = documents;
    check(documents.size() == 4, "A 的联调样例应有四份文书");
    check(documents[0].caseNo == documents[1].caseNo,
          "A 的样例应保留同一案号的两份文书");

    const auto causes = collectCauses(documents);
    check(causes == std::vector<std::string>{"劳动争议"}, "样例案由应去重");
    check(completeCauses(causes, "劳动") == std::vector<std::string>{"劳动争议"},
          "样例前缀补全：劳动 -> 劳动争议");
    check(findByCause(documents, "劳动争议") == std::vector<int>{0, 1, 2, 3},
          "样例案由查询应返回 0、1、2、3");
    check(findByKeyword(documents, "工资") == std::vector<int>{0, 2, 3},
          "样例工资查询应返回 0、2、3");
    check(findByTwoKeywords(documents, "工资", "加班") == std::vector<int>{0},
          "样例工资和加班查询应只返回 0");
    check(findByTwoKeywords(documents, "加班", "工资") == std::vector<int>{0},
          "双关键词查询不应限制关键词输入次序");
    check(findByKeyword(documents, "裁定如下") == std::vector<int>{1},
          "正文检索也应包括裁定书");
    check(findByCause(documents, "劳动").empty(), "案由查询应为精确匹配");
    check(findByKeyword(documents, "样例中不存在的关键词").empty(),
          "不存在的关键词应返回空列表");
    check(sameDocuments(documents, before), "查询不应改变 A 的文书和编号");
    std::cout << "[通过] A/C 四条 CSV 联调样例。\n";
}

void testCauseRules() {
    const std::vector<CaseDocument> documents{
        makeDocument(42, "案号甲", "劳动争议", "工资"),
        makeDocument(7, "案号甲", "劳动争议", "加班"),
        makeDocument(108, "案号乙", "劳动合同纠纷", "工资"),
        makeDocument(3, "案号丙", "民间借贷纠纷", "借款"),
        makeDocument(90, "案号丁", "劳动争议、人事争议", "人事"),
        makeDocument(12, "案号戊", "", "正文"),
        makeDocument(15, "案号己", " \t\r\n　 ", "正文"),
        makeDocument(23, "案号庚", " 劳动争议 ", "正文")
    };
    const auto before = documents;
    const auto causes = collectCauses(documents);
    check(causes == std::vector<std::string>{"劳动争议", "劳动合同纠纷", "民间借贷纠纷",
                                           "劳动争议、人事争议", " 劳动争议 "},
          "案由应去重、排除空白并保留原字段及首次出现次序");
    check(completeCauses(causes, "劳动") ==
              std::vector<std::string>{"劳动争议", "劳动合同纠纷", "劳动争议、人事争议"},
          "前缀补全应返回所有以劳动开头的案由");
    check(completeCauses(causes, "争议").empty(), "补全应只匹配开头，不能匹配中间片段");
    check(completeCauses(causes, "劳动争议、人事争议") ==
              std::vector<std::string>{"劳动争议、人事争议"},
          "完整词也可以作为前缀");
    check(completeCauses(causes, "劳动争议、人事争议后缀").empty(),
          "长于候选词的前缀应不命中");
    check(findByCause(documents, "劳动争议") == std::vector<int>{42, 7},
          "应返回真实 docId、保持文书顺序，且保留同案号多文书");
    check(findByCause(documents, "人事争议").empty(), "组合案由不应被拆开精确匹配");
    check(findByCause(documents, "劳动争议、人事争议") == std::vector<int>{90},
          "组合案由按整个字段精确匹配");
    check(findByCause(documents, " 劳动争议 ") == std::vector<int>{23},
          "非空案由的首尾空白应按原值保留");
    check(collectCauses({}).empty(), "空文书列表应产生空案由词表");
    check(completeCauses({}, "劳动").empty(), "空词表上的合法查询应返回空列表");
    check(findByCause({}, "劳动争议").empty(), "空文书列表上的合法案由查询应返回空列表");
    check(completeCauses({"ABC纠纷", "abc纠纷"}, "A") ==
              std::vector<std::string>{"ABC纠纷"}, "前缀匹配应区分英文大小写");
    check(sameDocuments(documents, before), "案由查询不应修改原始文书");
    std::cout << "[通过] C1 前缀、精确匹配、空值、组合案由和编号规则。\n";
}

void testSubstringRules() {
    check(containsNaive("工资", "工资"), "模式与正文完全相同时应命中");
    check(!containsNaive("工", "工资"), "模式比正文长时应返回 false");
    check(!containsNaive("", "工资"), "空正文不应命中合法关键词");
    check(containsNaive("工资需要支付", "工资"), "应匹配正文开头");
    check(containsNaive("需要支付工资", "工资"), "应匹配正文末尾");
    check(containsNaive("需要支付工资及加班费", "工资"), "应匹配正文中间");
    check(containsNaive("aaaaab", "aaab"), "重复片段发生失配后应继续尝试后续位置");
    check(!containsNaive("aaaaab", "aaac"), "重复片段最终不匹配时应返回 false");
    check(containsNaive("工资\n加班", "工资\n加班"), "应能匹配包含换行的非空关键词");
    check(containsNaive("劳动🙂争议", "🙂"), "有效 UTF-8 子串应保留原字节匹配");
    check(!containsNaive("Wage", "wage"), "正文匹配应区分英文大小写");
    check(!containsNaive("工资加班", "工资 加班"), "关键词内空格应按字面匹配");
    check(containsNaive("本案 工资 争议", " 工资 "), "非空关键词不应自动 trim");

    auto documents = std::vector<CaseDocument>{
        makeDocument(42, "同案号", "劳动争议", "工资工资，加班加班。"),
        makeDocument(7, "同案号", "劳动争议", "只请求工资。"),
        makeDocument(108, "案号乙", "劳动争议", "只请求加班费。"),
        makeDocument(3, "案号丙", "民间借贷纠纷", "借款利息。"),
        makeDocument(90, "案号丁", "劳动争议", ""),
        makeDocument(12, "案号戊", "其他", "先谈加班，随后请求工资。")
    };
    documents[1].documentType = "裁定书";
    documents[5].caseType = "刑事";
    documents[5].procedure = "二审";
    const auto before = documents;
    check(findByKeyword(documents, "工资") == std::vector<int>{42, 7, 12},
          "单词检索应覆盖全部文书类型、保留同案号并且每文书只返回一次");
    check(findByTwoKeywords(documents, "工资", "加班") == std::vector<int>{42, 12},
          "双词必须在同一正文同时出现，且无先后顺序要求");
    check(findByTwoKeywords(documents, "工资", "工资") == std::vector<int>{42, 7, 12},
          "重复的两个关键词应等价于单关键词查询");
    check(findByTwoKeywords(documents, "工资", "借款").empty(),
          "两个词分别出现在不同文书中时不应命中");
    check(findByKeyword({}, "工资").empty(), "空文书列表的单关键词查询应返回空列表");
    check(findByTwoKeywords({}, "工资", "加班").empty(),
          "空文书列表的双关键词查询应返回空列表");
    check(sameDocuments(documents, before), "正文查询不应修改原始文书");
    std::cout << "[通过] C2 双词 AND、重复词、UTF-8、全量检索及朴素参考。\n";
}

void testKmpRules() {
    const KmpMatcher overlapping("ababaca");
    check(overlapping.prefixTable() == std::vector<std::size_t>{0, 0, 1, 2, 3, 0, 1},
          "ababaca 的前缀表应与手算一致");
    const KmpMatcher repeated("aaaa");
    check(repeated.prefixTable() == std::vector<std::size_t>{0, 1, 2, 3},
          "aaaa 的前缀表应与手算一致");
    const KmpMatcher alternating("ababababca");
    check(alternating.prefixTable() ==
              std::vector<std::size_t>{0, 0, 1, 2, 3, 4, 5, 6, 0, 1},
          "ababababca 的前缀表应能处理连续多次回退");
    const KmpMatcher nested("aabaaab");
    check(nested.prefixTable() == std::vector<std::size_t>{0, 1, 0, 1, 2, 2, 3},
          "aabaaab 的前缀表应保留回退后仍可延伸的前后缀");

    check(overlapping.contains("abababababacababaca"), "KMP 多次失配回退后仍应命中");
    check(!overlapping.contains("ababababababac"), "KMP 部分匹配到文本结尾时不应误报");
    check(alternating.contains("abababababababca"), "周期模式失配后应找到重叠候选");
    check(containsKmp("aaaaaaab", "aaaab"), "重复字符回退后应继续匹配同一文本字符");
    check(!containsKmp("aaaaaaab", "aaaac"), "重复字符模式最终不命中时应返回 false");
    check(containsKmp("工资工资工资加班", "工资工资加班"), "中文重叠模式应命中");
    check(!containsKmp("工资工资工资加班", "工资工资休假"), "中文重叠模式失配不能误报");
    check(containsKmp("🙂🙂🙂案件", "🙂🙂案件"), "UTF-8 多字节重复模式应命中");
    check(!containsKmp("", "工资"), "KMP 空正文应返回 false");
    check(!containsKmp("工", "工资"), "KMP 模式更长时应返回 false");
    check(containsKmp("工资", "工资"), "KMP 模式与正文相等时应命中");
    check(containsKmp("本案 工资 争议", " 工资 "), "KMP 非空关键词不应自动 trim");
    check(!containsKmp("Wage", "wage"), "KMP 应区分英文大小写");
    check(containsKmp("工资\n加班", "工资\n加班"), "KMP 应保留关键词内的换行");

    // 一个模式对象可搜索多份正文，但不能跨正文延续部分匹配状态。
    const auto prefixBefore = overlapping.prefixTable();
    check(!overlapping.contains("abab"), "第一份正文只含前半段，不能算命中");
    check(!overlapping.contains("aca"), "第二份正文不能补齐上一份正文的部分匹配");
    check(overlapping.contains("xxababaca"), "同一个 matcher 应可再次命中完整模式");
    check(!overlapping.contains("ababacb"), "先前成功命中不应影响下一份不命中的正文");
    check(!overlapping.contains(""), "复用 matcher 搜索空正文时应返回 false");
    check(overlapping.prefixTable() == prefixBefore, "搜索不应修改已构建的前缀表");

    const KmpMatcher whitespace(" \t");
    check(whitespace.contains("x \ty"), "通用 KMP 类允许非空的纯空白模式");
    check(!whitespace.contains("x  y"), "通用 KMP 类的空白模式也应按字面比较");
    expectInvalid([] { const KmpMatcher empty(""); }, "通用 KMP 类的空模式");
    std::cout << "[通过] KMP 前缀表、多次回退、中文重叠、模式复用和空模式规则。\n";
}

void testInvalidInputs() {
    const std::vector<CaseDocument> emptyDocuments;
    const std::vector<std::string> emptyCauses;
    const std::vector<std::string> invalidInputs{"", " ", "\t\r\n", "　", " 　\t　\n"};
    for (const auto& invalid : invalidInputs) {
        expectInvalid([&] { completeCauses(emptyCauses, invalid); }, "空白前缀");
        expectInvalid([&] { findByCause(emptyDocuments, invalid); }, "空白案由");
        expectInvalid([&] { containsNaive("", invalid); }, "空白匹配词");
        expectInvalid([&] { containsKmp("", invalid); }, "KMP 业务接口的空白匹配词");
        expectInvalid([&] { findByKeyword(emptyDocuments, invalid); }, "空白单关键词");
        expectInvalid([&] { findByTwoKeywords(emptyDocuments, invalid, "工资"); },
                      "第一个关键词为空白");
        expectInvalid([&] { findByTwoKeywords(emptyDocuments, "工资", invalid); },
                      "第二个关键词为空白");
    }
    std::cout << "[通过] 空字符串、ASCII 空白和全角空格输入拒绝。\n";
}

void testReferenceComparison() {
    // 标准库仅作为测试参考；被测模块的正文检索必须自行逐字符比较。
    std::mt19937 generator(20261125);
    const std::string alphabet = "abcABC01_";
    std::uniform_int_distribution<int> textLength(0, 64);
    std::uniform_int_distribution<int> patternLength(1, 12);
    std::uniform_int_distribution<std::size_t> letter(0, alphabet.size() - 1);
    constexpr int trials = 800;
    for (int trial = 0; trial < trials; ++trial) {
        std::string text;
        std::string pattern;
        const int size = textLength(generator);
        for (int i = 0; i < size; ++i) {
            text += alphabet[letter(generator)];
        }
        const int patternSize = patternLength(generator);
        for (int i = 0; i < patternSize; ++i) {
            pattern += alphabet[letter(generator)];
        }
        if (trial % 3 == 0 && !text.empty()) {
            std::uniform_int_distribution<std::size_t> startPosition(0, text.size() - 1);
            pattern = text.substr(startPosition(generator), static_cast<std::size_t>(patternSize));
        }
        const bool expected = text.find(pattern) != std::string::npos;
        check(containsNaive(text, pattern) == expected,
              "朴素算法与标准库参考结果不一致，随机样例编号 " + std::to_string(trial));
        check(containsKmp(text, pattern) == expected,
              "KMP 与标准库参考结果不一致，随机样例编号 " + std::to_string(trial));
    }
    std::cout << "[通过] 800 组固定种子随机字符串：KMP、朴素算法与标准库对照。\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "用法：module_c_tests [A 模块联调样例 CSV 路径]\n";
        return 2;
    }
    const std::string csvPath = argc == 2 ? argv[1] : "../court_module_a/examples/sample.csv";
    try {
        testHandoffSample(csvPath);
        testCauseRules();
        testSubstringRules();
        testKmpRules();
        testInvalidInputs();
        testReferenceComparison();
        std::cout << "C1 / C2 全部通过，共 " << checksPassed << " 项检查。\n";
    } catch (const std::exception& error) {
        std::cerr << "C 模块检查失败（此前已通过 " << checksPassed << " 项）："
                  << error.what() << '\n';
        return 1;
    }
    return 0;
}
