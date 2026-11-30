#include "AhoCorasick.h"
#include "AdvancedSearch.h"
#include "CauseTrie.h"
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
int checks = 0;
void check(bool condition, const std::string& message) {
    ++checks;
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    try {
        const std::vector<std::string> causes{
            "劳动争议", "劳动合同纠纷", "民间借贷纠纷", "劳动争议"
        };
        const CauseTrie trie(causes);
        check(trie.complete("劳动") ==
              std::vector<std::string>({"劳动争议", "劳动合同纠纷"}),
              "Trie 案由补全或原始顺序错误");
        check(trie.complete("借贷") .empty(), "Trie 应只匹配前缀，不匹配中间片段");
        check(trie.complete("不存在").empty(), "Trie 未命中应返回空列表");

        const std::vector<std::string> patterns{"he", "she", "his", "hers", "工资", "加班"};
        const AhoCorasick ac(patterns);
        ACScanStats stats;
        const auto found = ac.scanAll("ushers；请求支付工资及加班费", &stats);
        check(found == std::vector<bool>({true, true, false, true, true, true}),
              "AC 自动机未正确处理后缀模式或中文模式");
        check(stats.bytesScanned == std::string("ushers；请求支付工资及加班费").size(),
              "AC 应只扫描正文一次");

        std::vector<CaseDocument> docs(4);
        docs[0].docId = 9; docs[0].content = "请求支付工资及加班费";
        docs[1].docId = 3; docs[1].content = "请求支付工资";
        docs[2].docId = 7; docs[2].content = "请求支付加班费";
        docs[3].docId = 2; docs[3].content = "其他争议";
        const std::vector<std::string> terms{"工资", "加班"};
        const auto acResult = findAllKeywordsAC(docs, terms);
        const auto kmpResult = findAllKeywordsKmp(docs, terms);
        check(acResult.docIds == std::vector<int>{9}, "AC 多词 AND 查询结果错误");
        check(acResult.docIds == kmpResult.docIds, "AC 与逐词 KMP 结果不一致");
        std::size_t totalBytes = 0;
        for (const auto& doc : docs) totalBytes += doc.content.size();
        check(acResult.bytesScanned == totalBytes, "AC 应对每篇文书正文只扫描一遍");
        check(acResult.documentsScanned == docs.size() &&
              kmpResult.documentsScanned == docs.size(), "文书扫描数量统计错误");
        check(acResult.scanMilliseconds >= 0 && kmpResult.scanMilliseconds >= 0,
              "耗时统计不能为负数");

        std::mt19937 rng(20261128);
        const std::string alphabet = "abcde";
        for (int trial = 0; trial < 500; ++trial) {
            std::vector<std::string> randomPatterns;
            const int patternCount = 1 + static_cast<int>(rng() % 5);
            for (int p = 0; p < patternCount; ++p) {
                std::string pattern;
                const int length = 1 + static_cast<int>(rng() % 4);
                for (int j = 0; j < length; ++j) pattern += alphabet[rng() % alphabet.size()];
                randomPatterns.push_back(pattern);
            }
            std::vector<CaseDocument> randomDocs(3);
            for (int d = 0; d < 3; ++d) {
                randomDocs[d].docId = d;
                const int length = static_cast<int>(rng() % 30);
                for (int j = 0; j < length; ++j)
                    randomDocs[d].content += alphabet[rng() % alphabet.size()];
            }
            const auto randomAC = findAllKeywordsAC(randomDocs, randomPatterns);
            const auto randomKMP = findAllKeywordsKmp(randomDocs, randomPatterns);
            check(randomAC.docIds == randomKMP.docIds,
                  "随机样例中 AC 与逐词 KMP 结果不一致，编号 " + std::to_string(trial));
        }
        std::cout << "进阶算法检查全部通过，共 " << checks << " 项。\n";
        std::cout << "AC 扫描字节数=" << acResult.bytesScanned
                  << "，逐词 KMP 扫描字节数=" << kmpResult.bytesScanned
                  << "；结果一致。\n";
    } catch (const std::exception& error) {
        std::cerr << "进阶算法测试失败：" << error.what() << '\n';
        return 1;
    }
    return 0;
}
