#include "AdvancedSearch.h"
#include "AhoCorasick.h"
#include "KmpMatcher.h"
#include <chrono>
#include <stdexcept>

namespace {
using Clock = std::chrono::steady_clock;
double milliseconds(Clock::duration duration) {
    return std::chrono::duration<double, std::milli>(duration).count();
}
void validateKeywords(const std::vector<std::string>& keywords) {
    if (keywords.empty()) throw std::invalid_argument("至少输入一个关键词。");
    for (const auto& keyword : keywords)
        if (keyword.empty()) throw std::invalid_argument("关键词不能为空。");
}
}

MultiPatternResult findAllKeywordsAC(const std::vector<CaseDocument>& documents,
                                     const std::vector<std::string>& keywords) {
    validateKeywords(keywords);
    MultiPatternResult result;
    auto beginBuild = Clock::now();
    const AhoCorasick automaton(keywords);
    result.buildMilliseconds = milliseconds(Clock::now() - beginBuild);

    auto beginScan = Clock::now();
    for (const auto& document : documents) {
        ++result.documentsScanned;
        ACScanStats stats;
        const auto found = automaton.scanAll(document.content, &stats);
        result.bytesScanned += stats.bytesScanned;
        result.comparisonsOrTransitions += stats.transitions;
        bool allFound = true;
        for (bool matched : found) if (!matched) { allFound = false; break; }
        if (allFound) result.docIds.push_back(document.docId);
    }
    result.scanMilliseconds = milliseconds(Clock::now() - beginScan);
    return result;
}

MultiPatternResult findAllKeywordsKmp(const std::vector<CaseDocument>& documents,
                                      const std::vector<std::string>& keywords) {
    validateKeywords(keywords);
    MultiPatternResult result;
    auto beginBuild = Clock::now();
    std::vector<KmpMatcher> matchers;
    matchers.reserve(keywords.size());
    for (const auto& keyword : keywords) matchers.emplace_back(keyword);
    result.buildMilliseconds = milliseconds(Clock::now() - beginBuild);

    auto beginScan = Clock::now();
    for (const auto& document : documents) {
        ++result.documentsScanned;
        bool allFound = true;
        for (const auto& matcher : matchers) {
            std::size_t bytes = 0, comparisons = 0;
            if (!matcher.contains(document.content, &bytes, &comparisons)) allFound = false;
            result.bytesScanned += bytes;
            result.comparisonsOrTransitions += comparisons;
            if (!allFound) break;
        }
        if (allFound) result.docIds.push_back(document.docId);
    }
    result.scanMilliseconds = milliseconds(Clock::now() - beginScan);
    return result;
}
