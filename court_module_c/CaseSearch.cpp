#include "CaseSearch.h"
#include "KmpMatcher.h"
#include "CauseTrie.h"
#include <stdexcept>

namespace {

bool isAsciiSpace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
           ch == '\v' || ch == '\f';
}

bool isBlank(const std::string& value) {
    const std::string fullWidthSpace = "\xE3\x80\x80";
    for (std::size_t i = 0; i < value.size();) {
        if (isAsciiSpace(value[i])) {
            ++i;
        } else if (value.compare(i, fullWidthSpace.size(), fullWidthSpace) == 0) {
            i += fullWidthSpace.size();
        } else {
            return false;
        }
    }
    return true;
}

void requireNonBlank(const std::string& value, const char* message) {
    if (isBlank(value)) {
        throw std::invalid_argument(message);
    }
}


// 只在公共入口完成非空检查后调用，避免逐篇重复检查同一关键词。
bool containsUnchecked(const std::string& text, const std::string& keyword) {
    if (keyword.size() > text.size()) {
        return false;
    }
    const std::size_t lastStart = text.size() - keyword.size();
    for (std::size_t start = 0; start <= lastStart; ++start) {
        std::size_t matched = 0;
        while (matched < keyword.size() && text[start + matched] == keyword[matched]) {
            ++matched;
        }
        if (matched == keyword.size()) {
            return true;
        }
    }
    return false;
}

}  // namespace

std::vector<std::string> collectCauses(const std::vector<CaseDocument>& documents) {
    std::vector<std::string> causes;
    for (const CaseDocument& document : documents) {
        if (isBlank(document.cause)) {
            continue;
        }
        bool alreadyAdded = false;
        for (const std::string& existing : causes) {
            if (existing == document.cause) {
                alreadyAdded = true;
                break;
            }
        }
        if (!alreadyAdded) {
            causes.push_back(document.cause);
        }
    }
    return causes;
}

std::vector<std::string> completeCauses(const std::vector<std::string>& causes,
                                      const std::string& prefix) {
    requireNonBlank(prefix, "案由前缀不能为空，请重新输入。");
    const CauseTrie trie(causes);
    return trie.complete(prefix);
}

std::vector<int> findByCause(const std::vector<CaseDocument>& documents,
                           const std::string& cause) {
    requireNonBlank(cause, "案由不能为空，请重新输入。");
    std::vector<int> matches;
    for (const CaseDocument& document : documents) {
        if (document.cause == cause) {
            matches.push_back(document.docId);
        }
    }
    return matches;
}

bool containsNaive(const std::string& text, const std::string& keyword) {
    requireNonBlank(keyword, "关键词不能为空，请重新输入。");
    return containsUnchecked(text, keyword);
}

bool containsKmp(const std::string& text, const std::string& keyword) {
    requireNonBlank(keyword, "关键词不能为空，请重新输入。");
    const KmpMatcher matcher(keyword);
    return matcher.contains(text);
}

std::vector<int> findByKeyword(const std::vector<CaseDocument>& documents,
                             const std::string& keyword) {
    requireNonBlank(keyword, "关键词不能为空，请重新输入。");
    // 同一关键词的前缀表在所有文书之间复用，不逐篇重新构造。
    const KmpMatcher matcher(keyword);
    std::vector<int> matches;
    for (const CaseDocument& document : documents) {
        if (matcher.contains(document.content)) {
            matches.push_back(document.docId);
        }
    }
    return matches;
}

std::vector<int> findByTwoKeywords(const std::vector<CaseDocument>& documents,
                                 const std::string& firstKeyword,
                                 const std::string& secondKeyword) {
    requireNonBlank(firstKeyword, "第一个关键词不能为空，请重新输入。");
    requireNonBlank(secondKeyword, "第二个关键词不能为空，请重新输入。");
    if (firstKeyword == secondKeyword) {
        return findByKeyword(documents, firstKeyword);
    }
    const KmpMatcher firstMatcher(firstKeyword);
    const KmpMatcher secondMatcher(secondKeyword);
    std::vector<int> matches;
    for (const CaseDocument& document : documents) {
        if (firstMatcher.contains(document.content) &&
            secondMatcher.contains(document.content)) {
            matches.push_back(document.docId);
        }
    }
    return matches;
}
