#ifndef COURT_CAUSE_TRIE_H
#define COURT_CAUSE_TRIE_H

#include <cstddef>
#include <memory>
#include <utility>
#include <string>
#include <vector>

// Trie 字典树：按 UTF-8 字节建立前缀路径，终止节点保存完整案由。
class CauseTrie {
public:
    CauseTrie();
    explicit CauseTrie(const std::vector<std::string>& causes);
    void insert(const std::string& cause);
    std::vector<std::string> complete(const std::string& prefix,
                                      std::size_t limit = 0) const;

private:
    struct Node {
        bool terminal = false;
        std::size_t order = 0;
        std::string value;
        std::vector<std::pair<unsigned char, std::unique_ptr<Node>>> children;
    };
    Node root_;
    std::size_t nextOrder_ = 0;
    static Node* findChild(Node& node, unsigned char byte);
    static const Node* findChild(const Node& node, unsigned char byte);
    static void collect(const Node& node, std::vector<std::pair<std::size_t, std::string>>& out);
};

#endif
