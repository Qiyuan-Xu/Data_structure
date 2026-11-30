#ifndef COURT_AHO_CORASICK_H
#define COURT_AHO_CORASICK_H

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

struct ACScanStats {
    std::size_t bytesScanned = 0;
    std::size_t transitions = 0;
    std::size_t matchesReported = 0;
};

// Aho-Corasick 多模式匹配：Trie + failure links，一次扫描识别多个模式串。
class AhoCorasick {
public:
    explicit AhoCorasick(const std::vector<std::string>& patterns);
    std::vector<bool> scanAll(const std::string& text,
                              ACScanStats* stats = nullptr) const;
    std::size_t patternCount() const;

private:
    struct Node {
        std::unordered_map<unsigned char, std::size_t> next;
        std::size_t failure = 0;
        std::vector<std::size_t> outputs;
    };
    std::vector<Node> nodes_;
    std::size_t patternCount_;
};

#endif
