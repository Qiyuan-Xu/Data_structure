#include "KmpMatcher.h"
#include <stdexcept>

KmpMatcher::KmpMatcher(const std::string& pattern)
    : pattern_(pattern), prefix_(pattern.size(), 0) {
    if (pattern_.empty()) {
        throw std::invalid_argument("KMP 模式串不能为空。");
    }

    // 已匹配长度 matched 失配时，沿前一个位置的前缀表寻找更短候选。
    for (std::size_t i = 1, matched = 0; i < pattern_.size(); ++i) {
        while (matched > 0 && pattern_[i] != pattern_[matched]) {
            matched = prefix_[matched - 1];
        }
        if (pattern_[i] == pattern_[matched]) {
            ++matched;
        }
        prefix_[i] = matched;
    }
}

bool KmpMatcher::contains(const std::string& text) const {
    return contains(text, nullptr, nullptr);
}

bool KmpMatcher::contains(const std::string& text, std::size_t* bytesScanned,
                          std::size_t* comparisons) const {
    std::size_t scanned = 0;
    std::size_t compared = 0;
    if (pattern_.empty() || pattern_.size() > text.size()) {
        if (bytesScanned) *bytesScanned = 0;
        if (comparisons) *comparisons = 0;
        return false;
    }
    std::size_t matched = 0;
    for (char byte : text) {
        ++scanned;
        while (matched > 0) {
            ++compared;
            if (byte == pattern_[matched]) break;
            matched = prefix_[matched - 1];
        }
        ++compared;
        if (byte == pattern_[matched]) ++matched;
        if (matched == pattern_.size()) {
            if (bytesScanned) *bytesScanned = scanned;
            if (comparisons) *comparisons = compared;
            return true;
        }
    }
    if (bytesScanned) *bytesScanned = scanned;
    if (comparisons) *comparisons = compared;
    return false;
}

const std::vector<std::size_t>& KmpMatcher::prefixTable() const {
    return prefix_;
}
