#ifndef COURT_CASE_SEARCH_H
#define COURT_CASE_SEARCH_H

#include "CaseDocument.h"
#include <string>
#include <vector>

// C1：收集非空案由，顺序去重，保留首次出现的顺序和原字段内容。
std::vector<std::string> collectCauses(const std::vector<CaseDocument>& documents);

// 按输入前缀补全案由，结果沿用 causes 的顺序。
// prefix 为空或只含空白时抛出 std::invalid_argument。
std::vector<std::string> completeCauses(const std::vector<std::string>& causes,
                                      const std::string& prefix);

// 按完整案由精确查询，返回文书的 docId；同案号的多份文书分别保留。
// cause 为空或只含空白时抛出 std::invalid_argument。
std::vector<int> findByCause(const std::vector<CaseDocument>& documents,
                           const std::string& cause);

// C2：手写朴素子串匹配，按 UTF-8 字节原样比较，不分词或转换大小写。
// keyword 为空或只含空白时抛出 std::invalid_argument。
bool containsNaive(const std::string& text, const std::string& keyword);

// 手写 KMP 单篇查询，建表与扫描合计 O(n + m)。
// 与 containsNaive 一样拒绝空关键词和仅含空白的关键词。
bool containsKmp(const std::string& text, const std::string& keyword);

// 使用 KMP：关键词只建表一次，全量查询为 O(T + N + m)。
std::vector<int> findByKeyword(const std::vector<CaseDocument>& documents,
                             const std::string& keyword);

// 两词必须在同一份正文中同时出现，顺序和间距不限；每份文书只返回一次。
// 任一关键词为空或只含空白时抛出 std::invalid_argument。
// 不同词各建表一次，同词复用单词查询；时间为 O(T + N + m1 + m2)。
std::vector<int> findByTwoKeywords(const std::vector<CaseDocument>& documents,
                                 const std::string& firstKeyword,
                                 const std::string& secondKeyword);

#endif
