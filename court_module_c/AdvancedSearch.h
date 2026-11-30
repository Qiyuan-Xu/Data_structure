#ifndef COURT_ADVANCED_SEARCH_H
#define COURT_ADVANCED_SEARCH_H

#include "CaseDocument.h"
#include <cstddef>
#include <string>
#include <vector>

struct MultiPatternResult {
    std::vector<int> docIds;
    std::size_t documentsScanned = 0;
    std::size_t bytesScanned = 0;
    std::size_t comparisonsOrTransitions = 0;
    double buildMilliseconds = 0.0;
    double scanMilliseconds = 0.0;
};

// AC 自动机：一篇文书只扫描一次，返回同时包含全部关键词的文书。
MultiPatternResult findAllKeywordsAC(const std::vector<CaseDocument>& documents,
                                     const std::vector<std::string>& keywords);

// 对照方案：每个关键词分别运行一次 KMP，语义与 AC 的 AND 查询一致。
MultiPatternResult findAllKeywordsKmp(const std::vector<CaseDocument>& documents,
                                      const std::vector<std::string>& keywords);

#endif
